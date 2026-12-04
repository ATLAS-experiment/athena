/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#undef NDEBUG

#include "xAODInDetMeasurement/StripClusterAuxContainer.h"
#include "xAODInDetMeasurement/StripClusterContainer.h"

#include "src/detail/SharedHitCounter.h"

#include "Acts/EventData/TrackContainer.hpp"
#include "Acts/EventData/VectorMultiTrajectory.hpp"
#include "Acts/EventData/VectorTrackContainer.hpp"

#include <cassert>
#include <iostream>
#include <memory>
#include <vector>

int main() {
  xAOD::StripClusterContainer clusters;
  xAOD::StripClusterAuxContainer aux;
  clusters.setStore(&aux);
  for (std::size_t i = 0; i < 4; ++i) clusters.push_back(std::make_unique<xAOD::StripCluster>());

  Acts::VectorTrackContainer trackBackend;
  Acts::VectorMultiTrajectory stateBackend;
  Acts::TrackContainer<Acts::VectorTrackContainer, Acts::VectorMultiTrajectory> tracks(trackBackend, stateBackend);
  ActsTrk::detail::SharedHitCounter counter;

  auto addTrack = [&](const std::vector<std::size_t>& hits) {
    auto track = tracks.makeTrack();
    for (std::size_t hit : hits) {
      auto state = track.appendTrackState(Acts::TrackStatePropMask::None);
      state.typeFlags().setIsMeasurement();
      const xAOD::UncalibratedMeasurement* cluster = clusters.at(hit);
      state.setUncalibratedSourceLink(ActsTrk::detail::MeasurementCalibratorBase::pack(cluster));
    }
    return track;
  };
  auto count = [&](auto& track, bool remove) {
    auto [nShared, nBad] = counter.computeSharedHits(
        track, tracks, clusters.size(), [](const xAOD::UncalibratedMeasurement& hit) { return hit.index(); }, remove);
    assert(nBad == 0);
    return nShared;
  };
  auto reject = [&](auto& track) {
    count(track, true);
    assert(track.nSharedHits() == 0);
    tracks.removeTrack(track.index());
  };

  auto first = addTrack({0, 1});
  count(first, false);

  // A rejected track releases the hit only it used
  auto rejected = addTrack({0, 1, 2});
  count(rejected, false);
  assert(rejected.nSharedHits() == 2 && first.nSharedHits() == 2);
  reject(rejected);
  assert(first.nSharedHits() == 0);

  auto second = addTrack({2, 3});
  count(second, false);
  assert(second.nSharedHits() == 0 && first.nSharedHits() == 0);

  // Hits shared by two other tracks stay shared
  auto third = addTrack({1});
  count(third, false);
  assert(third.nSharedHits() == 1 && first.nSharedHits() == 1);
  auto rejectedToo = addTrack({0, 1});
  count(rejectedToo, false);
  assert(first.nSharedHits() == 2);
  reject(rejectedToo);
  assert(third.nSharedHits() == 1 && first.nSharedHits() == 1);

  std::cout << "SharedHitCounterTest passed\n";
  return 0;
}
