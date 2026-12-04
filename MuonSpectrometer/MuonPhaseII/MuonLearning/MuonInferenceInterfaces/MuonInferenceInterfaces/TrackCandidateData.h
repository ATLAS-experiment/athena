/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONINFERENCEINTERFACES_TRACKCANDIDATEDATA_H
#define MUONINFERENCEINTERFACES_TRACKCANDIDATEDATA_H

#include "AthenaKernel/CLASS_DEF.h"
#include "xAODMuon/MuonSegment.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace MuonML {

  /// One track candidate (= one seed handed to MsTrackFindingAlg), published by MlMsTrackSeeder
  /// for the TrackCandidateDumper. The segments are the seed's segments in seed order.
  struct TrackCandidate {
    std::vector<const xAOD::MuonSegment*> segments{};
    bool barrel{false};
    /// the baseline seeder builds start parameters for it (it reaches the fit)
    bool startParsOk{false};
    /// the baseline seeder's start parameters (valid if startParsOk): q/p [1/GeV, ACTS units],
    /// eta and phi of the start direction. Not the regressed ones, also with RegressorStartParameters.
    float startQOverP{0.f};
    float startEta{0.f};
    float startPhi{0.f};
    /// private overlap marker of this seed only: MsTrackFindingAlg triggers the markers of a seed
    /// when its fit gives a track, so after MSTrackFinderAlg it is 1 exactly for the fitted seeds
    std::shared_ptr<std::uint8_t> fitMarker{};
    /// track regressor prediction (RegressorGraph) when the regressor runs
    bool hasPrediction{false};
    float predPtq{0.f};  //!< q*pT [GeV]
    float predEta{0.f};
    float predPhi{0.f};
  };

  /// All candidates of an event, in the order MsTrackFindingAlg fits them
  using TrackCandidateData = std::vector<TrackCandidate>;

}  // namespace MuonML

CLASS_DEF(MuonML::TrackCandidateData, 877512, 1)

#endif
