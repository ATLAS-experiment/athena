/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
#ifndef DERIVATIONFRAMEWORKLLP_QUIRKTRUTHCANDIDATESELECTOR_H
#define DERIVATIONFRAMEWORKLLP_QUIRKTRUTHCANDIDATESELECTOR_H

#include "AthenaBaseComps/AthAlgTool.h"
#include "GaudiKernel/ToolHandle.h"
#include "StoreGate/ReadHandleKeyArray.h"
#include "StoreGate/ReadHandleKey.h"

#include "xAODInDetMeasurement/SpacePointContainer.h"
#include "xAODTruth/TruthParticleContainer.h"

#include "InDetQuirkTracking/IQuirkCandidateSelectorTool.h"
#include "InDetQuirkTracking/IQuirkTrackFinderTool.h"

namespace DerivationFramework {

  /**
   * Builds the quirk pair candidate of an event from truth information.
   *
   * Space points are assigned to the two quirks using the truth unique IDs
   * written per space point in reconstruction. The true momenta are supplied
   * as the fit seed. Intended for development and for validation of the fit.
   */
  class QuirkTruthCandidateSelector
      : public extends<AthAlgTool, InDet::IQuirkCandidateSelectorTool> {
  public:
    using extends::extends;
    virtual ~QuirkTruthCandidateSelector() = default;

    virtual StatusCode initialize() override;

    virtual StatusCode candidates(
        const EventContext& ctx,
        std::vector<InDet::QuirkCandidate>& out) const override;

  private:
    ToolHandle<InDet::IQuirkTrackFinderTool> m_finder{this,
        "QuirkTrackFinderTool", "",
        "used to sample trajectories for the proximity fallback"};

    SG::ReadHandleKeyArray<xAOD::SpacePointContainer> m_spKeys{this,
        "SpacePointKeys", {"PixelSpacePoints", "SCT_SpacePoints"},
        "xAOD space point containers to read"};

    SG::ReadHandleKey<xAOD::TruthParticleContainer> m_truthKey{this,
        "TruthParticles", "TruthParticles", "truth particle container"};

    Gaudi::Property<int> m_quirkPdgId{this, "QuirkPdgId", 10000100,
        "PDG id of the quirk; the anti-quirk is its negative"};

    Gaudi::Property<std::string> m_truthIdDecor{this, "TruthIdDecoration",
        "truthUniqueIDs",
        "per space point truth unique IDs, written in reconstruction by "
        "SpacePointTruthDecoratorAlg"};

    Gaudi::Property<bool> m_allowProximityFallback{this,
        "AllowProximityFallback", true,
        "if the truth decoration is absent, assign space points by proximity "
        "to the true trajectory. The fallback discards strip space points "
        "displaced along the strip"};

    Gaudi::Property<double> m_maxAssignMm{this, "MaxAssignDistanceMm", 10.,
        "proximity fallback only: maximum distance from the true trajectory"};
  };

}  // namespace DerivationFramework

#endif
