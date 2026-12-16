/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "PrecisionLayerDecorAlg.h"

#include "StoreGate/ReadHandle.h"
#include "AthContainers/ConstAccessor.h"
#include "xAODMuonViews/ContainerDecorator.h"

#include <array>
#include <cmath>
#include <format>

namespace {
    std::uint8_t summaryValue(const xAOD::Muon& muon, const xAOD::MuonSummaryType type) {
        std::uint8_t value{0};
        /// Missing values (e.g. no NSW summary available) are treated as zero hits
        muon.summaryValue(value, type);
        return value;
    }
}

namespace MuonCombinedR4 {
    using LayerIndex = MuonR4::MuonHitCounts::LayerIndex;

    StatusCode PrecisionLayerDecorAlg::initialize() {
        ATH_CHECK(m_muonKey.initialize());
        ATH_CHECK(m_precLayerKey.initialize());
        ATH_CHECK(m_precHoleLayerKey.initialize());
        ATH_CHECK(m_isSmallKey.initialize());

        m_definition.minPrecisionHits = m_minPrecHits;
        m_definition.minMmHits = m_minMmHits;
        m_definition.minSTgcEtaHits = m_minSTgcHits;
        m_definition.minPrecisionHoles = m_minPrecHoles;
        m_definition.nswRegionEta = m_nswRegionEta;
        m_definition.excludeNsw = m_excludeNsw;

        ATH_MSG_INFO(std::format("Precision layer definition: >= {} precision hits per sector, NSW region |eta| > {:.2f} "
                                 "with >= {} MM or >= {} sTgc eta hits{}, hole layers >= {} holes",
                                 m_definition.minPrecisionHits, m_definition.nswRegionEta,
                                 m_definition.minMmHits, m_definition.minSTgcEtaHits,
                                 m_definition.excludeNsw ? " (NSW excluded)" : "",
                                 m_definition.minPrecisionHoles));
        return StatusCode::SUCCESS;
    }

    MuonR4::MuonHitCounts PrecisionLayerDecorAlg::hitCounts(const xAOD::Muon& muon) const {
        using enum xAOD::MuonSummaryType;
        MuonR4::MuonHitCounts counts{};
        counts.eta = muon.eta();
        counts.hits(LayerIndex::Inner, true) = summaryValue(muon, innerSmallHits);
        counts.hits(LayerIndex::Inner, false) = summaryValue(muon, innerLargeHits);
        counts.hits(LayerIndex::Middle, true) = summaryValue(muon, middleSmallHits);
        counts.hits(LayerIndex::Middle, false) = summaryValue(muon, middleLargeHits);
        counts.hits(LayerIndex::Outer, true) = summaryValue(muon, outerSmallHits);
        counts.hits(LayerIndex::Outer, false) = summaryValue(muon, outerLargeHits);
        counts.hits(LayerIndex::Extended, true) = summaryValue(muon, extendedSmallHits);
        counts.hits(LayerIndex::Extended, false) = summaryValue(muon, extendedLargeHits);

        counts.holes(LayerIndex::Inner, true) = summaryValue(muon, innerSmallHoles);
        counts.holes(LayerIndex::Inner, false) = summaryValue(muon, innerLargeHoles);
        counts.holes(LayerIndex::Middle, true) = summaryValue(muon, middleSmallHoles);
        counts.holes(LayerIndex::Middle, false) = summaryValue(muon, middleLargeHoles);
        counts.holes(LayerIndex::Outer, true) = summaryValue(muon, outerSmallHoles);
        counts.holes(LayerIndex::Outer, false) = summaryValue(muon, outerLargeHoles);
        counts.holes(LayerIndex::Extended, true) = summaryValue(muon, extendedSmallHoles);
        counts.holes(LayerIndex::Extended, false) = summaryValue(muon, extendedLargeHoles);

        counts.mmHits = summaryValue(muon, MMHits);
        static const SG::ConstAccessor<std::uint8_t> acc_sTgcEtaHits{"sTgcEtaHits"};
        counts.sTgcEtaHits = acc_sTgcEtaHits.isAvailable(muon) ? acc_sTgcEtaHits(muon) : 0;
        return counts;
    }

    PrecisionLayerDecorAlg::PrecisionLayerSummary
        PrecisionLayerDecorAlg::evaluate(const MuonR4::MuonHitCounts& counts) const {
        constexpr std::array<LayerIndex, 4> layers{LayerIndex::Inner, LayerIndex::Middle,
                                                   LayerIndex::Outer, LayerIndex::Extended};
        const PrecisionLayerDefinition& def{m_definition};
        PrecisionLayerSummary result{};
        const bool nswRegion = std::abs(counts.eta) > def.nswRegionEta;
        for (const LayerIndex layer : layers) {
            const unsigned small = counts.hits(layer, true);
            const unsigned large = counts.hits(layer, false);
            result.nSmallHits += small;
            result.nLargeHits += large;

            bool isPrecLayer{false};
            if (layer == LayerIndex::Inner && nswRegion) {
                /// In the NSW region the inner layer is evaluated from the NSW alone
                /// (MuonSelectionTool Run 3 definition). Inner MDT hits do not contribute.
                isPrecLayer = !def.excludeNsw &&
                              (counts.mmHits >= def.minMmHits || counts.sTgcEtaHits >= def.minSTgcEtaHits);
            } else {
                isPrecLayer = small >= def.minPrecisionHits || large >= def.minPrecisionHits;
            }
            if (isPrecLayer) {
                ++result.nPrecisionLayers;
                continue;
            }
            const unsigned nHoles = counts.holes(layer, true) + counts.holes(layer, false);
            if (nHoles >= def.minPrecisionHoles) {
                ++result.nPrecisionHoleLayers;
            }
        }
        return result;
    }

    StatusCode PrecisionLayerDecorAlg::execute(const EventContext& ctx) const {
        const xAOD::MuonContainer* muons{nullptr};
        ATH_CHECK(SG::get(muons, m_muonKey, ctx));

        xAOD::ContainerDecorator<xAOD::MuonContainer, std::uint8_t> dec_precLayers{m_precLayerKey, ctx};
        xAOD::ContainerDecorator<xAOD::MuonContainer, std::uint8_t> dec_precHoleLayers{m_precHoleLayerKey, ctx};
        xAOD::ContainerDecorator<xAOD::MuonContainer, std::uint8_t> dec_isSmall{m_isSmallKey, ctx};

        for (const xAOD::Muon* muon : *muons) {
            const PrecisionLayerSummary summary = evaluate(hitCounts(*muon));
            ATH_MSG_VERBOSE(std::format("Muon pT: {:.2f} GeV, eta: {:.3f}, author: {} - precision layers: {}, "
                                        "hole layers: {}, small hits: {}, large hits: {}",
                                        muon->pt() * 1.e-3, muon->eta(), static_cast<int>(muon->author()),
                                        summary.nPrecisionLayers, summary.nPrecisionHoleLayers,
                                        summary.nSmallHits, summary.nLargeHits));
            dec_precLayers(*muon) = summary.nPrecisionLayers;
            dec_precHoleLayers(*muon) = summary.nPrecisionHoleLayers;

            //TODO: Revisit this isSmall definition
            dec_isSmall(*muon) = summary.isSmall();
        }
        return StatusCode::SUCCESS;
    }
}
