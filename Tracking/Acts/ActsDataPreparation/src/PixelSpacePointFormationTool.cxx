/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "xAODMeasurementBase/UncalibratedMeasurementContainer.h"

#include "PixelSpacePointFormationTool.h"

namespace ActsTrk {

    PixelSpacePointFormationTool::PixelSpacePointFormationTool(const std::string& type,
                                                               const std::string& name,
                                                               const IInterface* parent)
    : base_class(type, name, parent)
    {}

    StatusCode
    PixelSpacePointFormationTool::producePixelSpacePoint(const EventContext& /*ctx*/,
                                                         const xAOD::PixelCluster& cluster,
                                                         xAOD::SpacePoint& sp) const
    {
      // the variances are chosen by the seeders
      sp.setSpacePoint(cluster.identifierHash(),
                       cluster.globalPosition(),
                       std::vector< const xAOD::UncalibratedMeasurement* >({&cluster}));
	
        return StatusCode::SUCCESS;
    }
}
