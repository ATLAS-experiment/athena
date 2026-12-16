/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ACTSTRK_DATAPREPARATION_PIXELSPACEPOINTFORMATIONTOOL_H
#define ACTSTRK_DATAPREPARATION_PIXELSPACEPOINTFORMATIONTOOL_H

#include "AthenaBaseComps/AthAlgTool.h"
#include "ActsToolInterfaces/IPixelSpacePointFormationTool.h"

#include "xAODInDetMeasurement/PixelClusterContainer.h"
#include "xAODInDetMeasurement/PixelClusterAuxContainer.h"
#include "xAODInDetMeasurement/SpacePointContainer.h"

#include <string>

namespace ActsTrk {
  /// @class PixelSpacePointFormationTool
  /// Tool to produce pixel space points.
  /// Pixel space points are obtained directly from the clusters,
  /// the variances are chosen by the seeders
  /// Space points are then recorded to storegate as ActsTrk::SpacePoint
  /// into an ActsTrk::SpacePointContainer in the PixelSpacePointFormationAlgorithm

  class PixelSpacePointFormationTool: public extends<AthAlgTool, ActsTrk::IPixelSpacePointFormationTool> {
  public:
    /// @name AthAlgTool methods
    //@{
    PixelSpacePointFormationTool(const std::string& type,
                                 const std::string& name,
                                 const IInterface* parent);
    virtual ~PixelSpacePointFormationTool() = default;
    //@}

    /// @name Production of space points
    //@{
    virtual StatusCode producePixelSpacePoint(const EventContext& ctx,
					      const xAOD::PixelCluster& cluster,
					      xAOD::SpacePoint& sp) const override;
    //@}

  };

}

#endif // ACTSTRKSPACEPOINTFORMATION_PIXELSPACEPOINTFORMATIONALG_H
