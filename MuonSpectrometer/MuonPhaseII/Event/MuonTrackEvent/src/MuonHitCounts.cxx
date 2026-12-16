/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "MuonTrackEvent/MuonHitCounts.h"

#include <stdexcept>

namespace {
    using LayerIndex = Muon::MuonStationIndex::LayerIndex;
    unsigned layerSlot(LayerIndex layer) {
        switch (layer) {
            case LayerIndex::Inner: return 0;
            case LayerIndex::Middle: return 1;
            case LayerIndex::Outer: return 2;
            case LayerIndex::Extended:
            case LayerIndex::BarrelExtended: return 3;
            default:
                break;
        }
        throw std::out_of_range("MuonHitCounts - Invalid layer index " +
                                Muon::MuonStationIndex::layerName(layer));
    }
}

namespace MuonR4 {
    std::uint8_t& MuonHitCounts::hits(LayerIndex layer, bool isSmall) {
        return precisionHits[layerSlot(layer)][isSmall];
    }
    std::uint8_t MuonHitCounts::hits(LayerIndex layer, bool isSmall) const {
        return precisionHits[layerSlot(layer)][isSmall];
    }
    std::uint8_t& MuonHitCounts::holes(LayerIndex layer, bool isSmall) {
        return precisionHoles[layerSlot(layer)][isSmall];
    }
    std::uint8_t MuonHitCounts::holes(LayerIndex layer, bool isSmall) const {
        return precisionHoles[layerSlot(layer)][isSmall];
    }
}
