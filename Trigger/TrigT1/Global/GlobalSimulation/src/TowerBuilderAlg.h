/*
 *   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */
#ifndef GLOBALSIM_TOWERBUILDERALG_H
#define GLOBALSIM_TOWERBUILDERALG_H

// Sums the LAr (and optionally Tile) cell Et into the 98 x 64 tower grid and
// writes the towers as TowerV4 TOBs, the input of JET1 and MET.

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteHandleKey.h"
#include "xAODCore/BaseContainer.h"

#include <array>
#include <string>

namespace GlobalSim {

  class TowerBuilderAlg : public AthReentrantAlgorithm {
  public:
    using AthReentrantAlgorithm::AthReentrantAlgorithm;

    virtual StatusCode initialize() override;
    virtual StatusCode execute(const EventContext& ctx) const override;

  private:
    SG::ReadHandleKey<xAOD::BaseContainer> m_cellsKey{
        this, "cells", "LArStripCells",
        "type=LArStripCell; LAr cells from LArCellPreparationAlg (its strip_cells output)"};

    SG::ReadHandleKey<xAOD::BaseContainer> m_tileCellsKey{
        this, "tile_cells", "",
        "type=TileCell; Tile cells (placeholder format, empty: no Tile input)"};

    SG::WriteHandleKey<xAOD::BaseContainer> m_towersKey{
        this, "towers", "GlobalSim_CellTowers",
        "type=TowerV4; Key for the tower output (v4 encoding)"};

    Gaudi::Property<float> m_minEt{
        this, "MinEt", 2.0, "Towers below this Et (GeV) are not written"};

    static constexpr int s_nEta{98};
    static constexpr int s_nPhi{64};
    using TowerSums = std::array<std::array<double, s_nPhi>, s_nEta>; // MeV

    // Maps the cell eta/phi codes to the tower index
    struct CellGrid {
      long etaCodesPerTower{0};
      long etaCodeOffset{0};
      long phiCodesPerTower{0};
    };
    CellGrid m_larGrid;
    CellGrid m_tileGrid;

    template <typename Spec>
    StatusCode makeGrid(CellGrid& grid, const std::string& label) const;

    template <typename Spec>
    void addCells(const xAOD::BaseContainer& cells, const CellGrid& grid,
                  TowerSums& sums, unsigned int& nOutside) const;
  };

} // namespace GlobalSim

#endif // GLOBALSIM_TOWERBUILDERALG_H
