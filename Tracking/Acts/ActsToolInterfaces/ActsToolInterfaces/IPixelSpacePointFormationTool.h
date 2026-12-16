/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef ACTSTOOLINTERFACES_IPIXELSPACEPOINTFORMATIONTOOL_H
#define ACTSTOOLINTERFACES_IPIXELSPACEPOINTFORMATIONTOOL_H

// Athena
#include "GaudiKernel/IAlgTool.h"
#include "GaudiKernel/EventContext.h"

#include "xAODInDetMeasurement/PixelCluster.h"
#include "xAODInDetMeasurement/SpacePointContainer.h"
#include "xAODInDetMeasurement/PixelClusterContainer.h"

namespace ActsTrk {

    /// @class IPixelSpacePointFormationTool
    /// Base class for pixel space point formation tool

    class IPixelSpacePointFormationTool : virtual public IAlgTool {
    public:
        DeclareInterfaceID(IPixelSpacePointFormationTool, 1, 0);

        /// @name Production of space points
        //@{
	virtual StatusCode producePixelSpacePoint(const EventContext& ctx,
						  const xAOD::PixelCluster& cluster,
						  xAOD::SpacePoint& sp) const = 0;
        //@}

    };

} // ACTSTOOLINTERFACES_IPIXELSPACEPOINTFORMATIONTOOL_H

#endif


