/*
 *   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */
#include "TowerBuilderAlg.h"

#include "GlobalSimulation/LArStripCell.h"
#include "GlobalSimulation/Object.h"
#include "GlobalSimulation/TileCell.h"
#include "GlobalSimulation/Tower.h"

#include "xAODCore/AuxContainerBase.h"

#include <algorithm>
#include <cmath>
#include <type_traits>
#include <utility>

namespace GlobalSim {

  namespace {
    template <typename Field>
    using BitsOf = typename std::remove_cvref_t<Field>::bits_type;

    // Bin width and lower edge of code 0
    template <typename Field>
    std::pair<double, double> widthAndOrigin(const Field& field) {
      const auto r0 = field.range(BitsOf<Field>{0});
      return {r0.second - r0.first, r0.first};
    }

    // a / b if it is an integer, -1 otherwise (with a tolerance, the scales are floats)
    long exactRatio(double a, double b) {
      const double r = a / b;
      const long n = std::lround(r);
      return std::abs(r - n) < 1e-4 * std::max(1.0, std::abs(r)) ? n : -1;
    }
  }

  template <typename Spec>
  StatusCode TowerBuilderAlg::makeGrid(CellGrid& grid, const std::string& label) const {
    const auto [cellEtaWidth, cellEtaOrigin] = widthAndOrigin(Spec::eta);
    const auto [cellPhiWidth, cellPhiOrigin] = widthAndOrigin(Spec::phi);
    const auto [towerEtaWidth, towerEtaOrigin] = widthAndOrigin(v4::Tower::eta);
    const auto [towerPhiWidth, towerPhiOrigin] = widthAndOrigin(v4::Tower::phi);

    grid.etaCodesPerTower = exactRatio(towerEtaWidth, cellEtaWidth);
    grid.etaCodeOffset = exactRatio(cellEtaOrigin - towerEtaOrigin, cellEtaWidth);
    grid.phiCodesPerTower = exactRatio(towerPhiWidth, cellPhiWidth);
    const long phiCodes = 1L << BitsOf<decltype(Spec::phi)>{}.size();

    if (grid.etaCodesPerTower <= 0 || grid.phiCodesPerTower <= 0
        || grid.etaCodeOffset < 0
        || cellPhiOrigin != towerPhiOrigin
        || grid.phiCodesPerTower * s_nPhi != phiCodes) {
      ATH_MSG_ERROR(label << " grid (eta " << cellEtaWidth << " from " << cellEtaOrigin << ", phi "
                    << cellPhiWidth << ", " << phiCodes << " codes) does not divide the tower grid (eta "
                    << towerEtaWidth << " from " << towerEtaOrigin << ", phi " << towerPhiWidth << ")");
      return StatusCode::FAILURE;
    }
    return StatusCode::SUCCESS;
  }

  template <typename Spec>
  void TowerBuilderAlg::addCells(const xAOD::BaseContainer& cells, const CellGrid& grid,
                                 TowerSums& sums, unsigned int& nOutside) const {
    for (const SG::AuxElement* elem : cells) {
      Object<Spec> cell(*elem);

      const long etaCode = static_cast<long>(cell.eta.code()) + grid.etaCodeOffset;
      const long phiCode = static_cast<long>(cell.phi.code());
      if (etaCode < 0 || etaCode >= s_nEta * grid.etaCodesPerTower) {
        ++nOutside;
        continue;
      }

      sums[etaCode / grid.etaCodesPerTower][phiCode / grid.phiCodesPerTower] += cell.et.value(true);
    }
  }

  StatusCode TowerBuilderAlg::initialize() {
    ATH_CHECK(m_cellsKey.initialize());
    ATH_CHECK(m_tileCellsKey.initialize(SG::AllowEmpty));
    ATH_CHECK(m_towersKey.initialize());

    ATH_CHECK(makeGrid<LArStripCell>(m_larGrid, "LArStripCell"));
    ATH_CHECK(makeGrid<TileCell>(m_tileGrid, "TileCell"));

    ATH_MSG_INFO("Tower grid " << s_nEta << " x " << s_nPhi << "; LAr cells from '" << m_cellsKey.key()
                 << "', Tile cells " << (m_tileCellsKey.empty() ? "not used" : "from '" + m_tileCellsKey.key() + "'")
                 << "; MinEt " << m_minEt.value() << " GeV");
    return StatusCode::SUCCESS;
  }

  StatusCode TowerBuilderAlg::execute(const EventContext& ctx) const {
    //Local variable sums uses 50176 bytes of stack space
    //coverity[STACK_USE]
    TowerSums sums{};
    unsigned int nOutside = 0;

    auto cells = SG::makeHandle(m_cellsKey, ctx);
    if (!cells.isValid()) {
      ATH_MSG_ERROR("No LAr cells in '" << m_cellsKey.key() << "'. Run --presim lasp with "
                    << "--postConfig LArCellPreparation.strip_cells=" << m_cellsKey.key());
      return StatusCode::FAILURE;
    }
    addCells<LArStripCell>(*cells, m_larGrid, sums, nOutside);

    std::size_t nTile = 0;
    if (!m_tileCellsKey.empty()) {
      auto tileCells = SG::makeHandle(m_tileCellsKey, ctx);
      ATH_CHECK(tileCells.isValid());
      addCells<TileCell>(*tileCells, m_tileGrid, sums, nOutside);
      nTile = tileCells->size();
    }

    auto tobs = std::make_unique<xAOD::BaseContainer>();
    auto tobsAux = std::make_unique<xAOD::AuxContainerBase>();
    tobs->setStore(tobsAux.get());

    const auto [towerEtaWidth, towerEtaOrigin] = widthAndOrigin(v4::Tower::eta);
    const auto [towerPhiWidth, towerPhiOrigin] = widthAndOrigin(v4::Tower::phi);
    using PttBits = BitsOf<decltype(v4::Tower::ptt)>;
    const double pttMaxEt = v4::Tower::ptt.range(PttBits{PttBits::max}).second; // GeV

    for (int iEta = 0; iEta < s_nEta; ++iEta) {
      for (int iPhi = 0; iPhi < s_nPhi; ++iPhi) {
        const double et = sums[iEta][iPhi] / 1000.; // GeV
        if (et < m_minEt) { continue; }

        tobs->push_back(std::make_unique<SG::AuxElement>());
        Object<v4::Tower> tob(*tobs->back());

        tob.ptt = static_cast<float>(et);
        tob.eta = static_cast<float>(towerEtaOrigin + (iEta + 0.5) * towerEtaWidth);
        tob.phi = static_cast<float>(towerPhiOrigin + (iPhi + 0.5) * towerPhiWidth);
        tob.flag_et_overflow = et >= pttMaxEt;
        tob.flag_error = false;
        tob.flag_next_tob_same_et = false;
        tob.flag_truncate = false;
      }
    }

    ATH_MSG_DEBUG("event " << ctx.evt() << ": " << cells->size() << " LAr and " << nTile
                  << " Tile cells (" << nOutside << " outside |eta| < 4.9) -> " << tobs->size()
                  << " towers into '" << m_towersKey.key() << "'");

    SG::WriteHandle<xAOD::BaseContainer> h(m_towersKey, ctx);
    ATH_CHECK(h.record(std::move(tobs), std::move(tobsAux)));
    return StatusCode::SUCCESS;
  }

} // namespace GlobalSim
