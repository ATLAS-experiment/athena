/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ACTSTRK_DATAPREPARATION_COREPIXELSPACEPOINTFORMATIONTOOL_H
#define ACTSTRK_DATAPREPARATION_COREPIXELSPACEPOINTFORMATIONTOOL_H

#include "AthenaBaseComps/AthAlgTool.h"
#include "ActsToolInterfaces/IPixelSpacePointFormationTool.h"

#include "xAODInDetMeasurement/PixelClusterContainer.h"
#include "xAODInDetMeasurement/SpacePointContainer.h"

namespace ActsTrk {

  /// @class CorePixelSpacePointFormationTool
  /// Pixel space point at the cluster global position. The variances are
  /// chosen by the seeders.

  class CorePixelSpacePointFormationTool : public extends<AthAlgTool, ActsTrk::IPixelSpacePointFormationTool> {
  public:
    using base_class::base_class;
    virtual ~CorePixelSpacePointFormationTool() = default;

    virtual StatusCode producePixelSpacePoint(const EventContext& ctx,
					      const xAOD::PixelCluster& cluster,
					      xAOD::SpacePoint& sp) const override;
  };

}

#endif
