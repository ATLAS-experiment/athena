/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "CorePixelSpacePointFormationTool.h"

#include "xAODMeasurementBase/UncalibratedMeasurementContainer.h"

namespace ActsTrk {

    StatusCode
    CorePixelSpacePointFormationTool::producePixelSpacePoint(const EventContext& /*ctx*/,
                                                             const xAOD::PixelCluster& cluster,
                                                             xAOD::SpacePoint& sp) const
    {
      sp.setSpacePoint(cluster.identifierHash(),
                       cluster.globalPosition(),
                       std::vector< const xAOD::UncalibratedMeasurement* >({&cluster}));
      return StatusCode::SUCCESS;
    }
}
