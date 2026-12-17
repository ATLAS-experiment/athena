/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "ActsGeometryInterfaces/GeometryContext.h"
namespace ActsTrk {
    GeometryContext GeometryContext::makeShallowCopy(const GeometryContext& upstream) {
        GeometryContext shallowCopy{};
        for (const auto& store : upstream.m_alignmentStores) {
            if (!store) {
                continue;
            }
            using ShallowStorage = DetectorAlignStore::ShallowStorage;
            ShallowStorage shallow{*store->trackingAlignment};
            auto copyStore = std::make_unique<DetectorAlignStore>(std::move(shallow));
            copyStore->geoModelAlignment = store->geoModelAlignment;
            copyStore->internalAlignment = store->internalAlignment;
            shallowCopy.setStore(std::move(copyStore));
        }
        return shallowCopy;
    }


}

