/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONTRACKEVENT_MUONHITCOUNTS_H
#define MUONTRACKEVENT_MUONHITCOUNTS_H

#include "MuonStationIndex/MuonStationIndex.h"

#include <array>
#include <cstdint>

namespace MuonR4 {
    /** @brief Hit counts of a muon from which the precision-layer quantities are evaluated.
     *         All counts correspond 1:1 to the persisted muon summary values
     *         (xAOD::MuonSummaryType), so the evaluation can be run in the reconstruction
     *         and on (D)AOD level. The precision hits of the inner layer contain the NSW hits
     *         (as in Run 3); the NSW hits are additionally available per technology. */
    struct MuonHitCounts {
        using LayerIndex = Muon::MuonStationIndex::LayerIndex;
        /** @brief Pseudorapidity of the muon. Selects whether the inner layer is evaluated from the NSW */
        float eta{0.f};
        /** @brief Precision hits & holes per layer (Inner, Middle, Outer, Extended) and sector (large=0, small=1) */
        std::array<std::array<std::uint8_t, 2>, 4> precisionHits{};
        std::array<std::array<std::uint8_t, 2>, 4> precisionHoles{};
        /** @brief NSW hits: xAOD::MMHits & the sTgc eta hits of both multilayers (decoration sTgcEtaHits) */
        std::uint8_t mmHits{0};
        std::uint8_t sTgcEtaHits{0};

        /** @brief Access to the precision hits of a given layer (BarrelExtended is mapped onto Extended) */
        std::uint8_t& hits(LayerIndex layer, bool isSmall);
        std::uint8_t hits(LayerIndex layer, bool isSmall) const;
        /** @brief Access to the precision holes of a given layer (BarrelExtended is mapped onto Extended) */
        std::uint8_t& holes(LayerIndex layer, bool isSmall);
        std::uint8_t holes(LayerIndex layer, bool isSmall) const;
    };
}
#endif
