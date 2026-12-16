/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONCOMBINEDALGSR4_PRECISIONLAYERDECORALG_H
#define MUONCOMBINEDALGSR4_PRECISIONLAYERDECORALG_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteDecorHandleKey.h"
#include "xAODMuon/MuonContainer.h"
#include "MuonTrackEvent/MuonHitCounts.h"

namespace MuonCombinedR4 {
    /** @brief Decorates the muons with the precision-layer quantities used by the CP::MuonSelectionTool
     *         (numberOfPrecisionLayers, numberOfPrecisionHoleLayers, isSmallGoodSectors).
     *         The quantities are evaluated from the persisted muon hit summary only, so the algorithm
     *         can be re-run on (D)AOD level with a different definition without reprocessing.
     *         The default definition reproduces the one applied by the MuonSelectionTool in Run 3
     *         (RecalcPrecisionLayerswNSW = true):
     *          - Middle / Outer / Extended layer: >= 3 precision hits in the small OR the large sector
     *          - Inner layer for |eta| > 1.3: NSW only, i.e. >= 4 MM hits OR >= 4 sTgc eta hits (both multilayers)
     *          - Inner layer for |eta| <= 1.3: >= 3 precision hits in the small OR the large sector
     *          - Hole layer: no precision layer and >= 3 precision holes (small + large sector)
     *         Phase-II counterpart of the Run 3 MuonPrecisionLayerDecorAlg, without the alignment effects on track. */
    class PrecisionLayerDecorAlg : public AthReentrantAlgorithm {
        public:
            using AthReentrantAlgorithm::AthReentrantAlgorithm;
            virtual ~PrecisionLayerDecorAlg() = default;
            virtual StatusCode initialize() override final;
            virtual StatusCode execute(const EventContext& ctx) const override final;
        private:
            /** @brief Precision layer definition, copied from the properties in initialize() */
            struct PrecisionLayerDefinition {
                /** @brief Minimum number of precision hits in one sector to count an MDT layer */
                unsigned minPrecisionHits{0};
                /** @brief Minimum number of MM hits to count the NSW as precision layer */
                unsigned minMmHits{0};
                /** @brief Minimum number of sTgc eta hits (both multilayers) to count the NSW as precision layer */
                unsigned minSTgcEtaHits{0};
                /** @brief Minimum number of precision holes (sum of both sectors) to count a hole layer */
                unsigned minPrecisionHoles{0};
                /** @brief Above this |eta| the inner layer is evaluated from the NSW counts only */
                float nswRegionEta{0.f};
                /** @brief Ignore the NSW completely (MuonSelectionTool: ExcludeNSWFromPrecisionLayers) */
                bool excludeNsw{false};
            };
            /** @brief Result of the precision layer evaluation of a muon */
            struct PrecisionLayerSummary {
                std::uint8_t nPrecisionLayers{0};
                std::uint8_t nPrecisionHoleLayers{0};
                unsigned nSmallHits{0};
                unsigned nLargeHits{0};
                /** @brief Muon predominantly in the small sectors */
                bool isSmall() const { return nSmallHits > nLargeHits; }
            };
            /** @brief Fill the hit counts from the summary values of the muon */
            MuonR4::MuonHitCounts hitCounts(const xAOD::Muon& muon) const;
            /** @brief Evaluate the precision layers from the hit counts */
            PrecisionLayerSummary evaluate(const MuonR4::MuonHitCounts& counts) const;

            SG::ReadHandleKey<xAOD::MuonContainer> m_muonKey{this, "MuonContainer", "Muons"};

            SG::WriteDecorHandleKey<xAOD::MuonContainer> m_precLayerKey{this, "PrecisionLayers", m_muonKey,
                                                                         "numberOfPrecisionLayers"};
            SG::WriteDecorHandleKey<xAOD::MuonContainer> m_precHoleLayerKey{this, "PrecisionHoleLayers", m_muonKey,
                                                                             "numberOfPrecisionHoleLayers"};
            SG::WriteDecorHandleKey<xAOD::MuonContainer> m_isSmallKey{this, "SmallGoodSectors", m_muonKey,
                                                                       "isSmallGoodSectors"};
            /// @name Precision layer definition. Defaults = MuonSelectionTool Run 3 definition
            /// @{
            Gaudi::Property<unsigned> m_minPrecHits{this, "minPrecisionHits", 3,
                                                    "Minimum number of precision hits in one sector to count an MDT layer"};
            Gaudi::Property<unsigned> m_minMmHits{this, "minMmHits", 4,
                                                  "Minimum number of MM hits to count the NSW as precision layer"};
            Gaudi::Property<unsigned> m_minSTgcHits{this, "minSTgcEtaHits", 4,
                                                    "Minimum number of sTgc eta hits (both multilayers) to count the NSW as precision layer"};
            Gaudi::Property<unsigned> m_minPrecHoles{this, "minPrecisionHoles", 3,
                                                     "Minimum number of precision holes (both sectors) to count a hole layer"};
            Gaudi::Property<float> m_nswRegionEta{this, "nswRegionEta", 1.3f,
                                                  "Above this |eta| the inner layer is evaluated from the NSW counts only"};
            Gaudi::Property<bool> m_excludeNsw{this, "excludeNsw", false,
                                               "Ignore the NSW in the precision layer count"};
            /// @}
            PrecisionLayerDefinition m_definition{};
    };
}
#endif
