/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
#ifndef DERIVATIONFRAMEWORKLLP_QUIRKTRUTHCANDIDATESELECTOR_H
#define DERIVATIONFRAMEWORKLLP_QUIRKTRUTHCANDIDATESELECTOR_H

#include "AthenaBaseComps/AthAlgTool.h"
#include "StoreGate/ReadHandleKeyArray.h"
#include "StoreGate/ReadHandleKey.h"

#include "xAODInDetMeasurement/SpacePointContainer.h"
#include "InDetIdentifier/PixelID.h"
#include "InDetIdentifier/SCT_ID.h"
#include "xAODTruth/TruthParticleContainer.h"

#include "InDetQuirkTracking/IQuirkCandidateSelectorTool.h"

namespace DerivationFramework {

  /**
   * Builds the quirk pair candidate from truth: space points are assigned to
   * the quirks by their truthUniqueIDs decoration.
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
    SG::ReadHandleKeyArray<xAOD::SpacePointContainer> m_spKeys{this,
        "SpacePointKeys", {"PixelSpacePoints", "SCT_SpacePoints"},
        "xAOD space point containers to read"};

    SG::ReadHandleKey<xAOD::TruthParticleContainer> m_truthKey{this,
        "TruthParticles", "TruthParticles", "truth particle container"};

    const PixelID* m_pixelId{nullptr};
    const SCT_ID* m_sctId{nullptr};

    Gaudi::Property<int> m_quirkPdgId{this, "QuirkPdgId", 10000100,
        "PDG id of the quirk; the anti-quirk is its negative"};

    Gaudi::Property<std::string> m_truthIdDecor{this, "TruthIdDecoration",
        "truthUniqueIDs",
        "per space point truth unique IDs, written in reconstruction by "
        "SpacePointTruthDecoratorAlg"};

    Gaudi::Property<double> m_pixelSigmaRPhi{this, "PixelSigmaRPhi", 0.0144,
        "r-phi resolution of a pixel space point in mm, 50 um / sqrt(12)"};
    Gaudi::Property<double> m_pixelSigmaLong{this, "PixelSigmaLong", 0.115,
        "z (barrel) or r (endcap) resolution of a pixel space point in mm, "
        "400 um / sqrt(12)"};
    Gaudi::Property<double> m_stripSigmaRPhi{this, "StripSigmaRPhi", 0.023,
        "r-phi resolution of a strip space point in mm, 80 um / sqrt(12)"};
  };

}  // namespace DerivationFramework

#endif
