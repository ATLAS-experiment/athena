/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

///////////////////////////////////////////////////////////////////
// IEMTrackMatchBuilder.h, (c) ATLAS Detector software 2008
///////////////////////////////////////////////////////////////////

#ifndef EGAMMAINTERFACES_IEMTRACKMATCHBUILDER_H
#define EGAMMAINTERFACES_IEMTRACKMATCHBUILDER_H

/** @class IEMTrackMatchBuilder
  Interface for the Reconstruction/egamma/egammaTools/EMTrackMatchBuilder

  @author Frederic Derue derue@lpnhe.in2p3.fr

CREATED : 01/09/2008
MODIFIED :
*/

// INCLUDE HEADER FILES:
#include "egammaInterfaces/IegammaBaseTool.h"

// Forward declarations
#include "GaudiKernel/EventContext.h"
#include "egammaRecEvent/egammaRecContainer.h"
#include "xAODCaloEvent/CaloClusterFwd.h"
#include "xAODTracking/TrackParticleContainerFwd.h"

class egammaRec;

class IEMTrackMatchBuilder : virtual public IAlgTool
{

public:
  /** @brief AlgTool interface methods */
  DeclareInterfaceID(IEMTrackMatchBuilder, 1, 0);

  /** @brief Virtual destructor*/
  virtual ~IEMTrackMatchBuilder(){};

  /** @brief execute method*/
  virtual StatusCode executeRec(const EventContext& ctx,
                                EgammaRecContainer* egammas) const = 0;
};

#endif

