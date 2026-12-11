/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
#ifndef INDETQUIRKTRACKING_QUIRKTRACKFINDERALG_H
#define INDETQUIRKTRACKING_QUIRKTRACKFINDERALG_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "StoreGate/WriteHandleKey.h"

#include "xAODTracking/TrackParticleContainer.h"

#include "InDetQuirkTracking/IQuirkCandidateSelectorTool.h"
#include "InDetQuirkTracking/IQuirkTrackFinderTool.h"
#include "InDetRecToolInterfaces/IInDetHardScatterSelectionTool.h"

namespace InDet {

  /**
   * Fits the quirk pair candidates of an event and records them as
   * TrackParticles.
   *
   * Candidates come from an IQuirkCandidateSelectorTool. The trajectory starts
   * at the primary vertex of the event.
   */
  class QuirkTrackFinderAlg : public AthReentrantAlgorithm {
  public:
    using AthReentrantAlgorithm::AthReentrantAlgorithm;

    virtual StatusCode initialize() override;
    virtual StatusCode execute(const EventContext& ctx) const override;

  private:
    ToolHandle<IQuirkCandidateSelectorTool> m_selector{this, "CandidateSelector",
        "", "builds the quirk pair candidates of the event"};

    ToolHandle<IQuirkTrackFinderTool> m_finder{this, "QuirkTrackFinderTool",
        "InDet::QuirkScanFitTool/QuirkScanFitTool"};

    ToolHandle<IInDetHardScatterSelectionTool> m_hardScatter{this,
        "HardScatterSelectionTool",
        "InDet::InDetHardScatterSelectionTool/HardScatterSelectionTool",
        "selects the vertex the trajectory starts at"};

    SG::WriteHandleKey<xAOD::TrackParticleContainer> m_outKey{this,
        "OutputTracks", "InDetQuirkTrackParticles",
        "output quirk TrackParticle container"};
  };

}  // namespace InDet

#endif
