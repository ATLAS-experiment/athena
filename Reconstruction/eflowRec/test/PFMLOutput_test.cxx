/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// Unit test of PFMLOutput::parse, the check of an ML particle flow model's output.

#include "../src/PFMLOutput.h"

#include <cmath>
#include <cstdint>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

namespace {
  // A valid output for 2 tracks and 2 clusters: a charged particle (track 1,
  // 40% of cluster 0) and a neutral one (60% of cluster 0, all of cluster 1).
  struct Output {
    std::vector<float> p4{10000.f, 0.5f, 1.f, 140.f, 5000.f, -1.f, 2.f, 0.f};
    std::vector<int64_t> classes{2, 3};
    std::vector<float> scores{0.9f, 0.8f};
    std::vector<int64_t> trackEdges{0, 1};
    std::vector<int64_t> clusterEdges{0, 0, 1, 0, 1, 1};
    std::vector<float> clusterWeights{0.4f, 0.6f, 1.f};

    std::string parse(std::vector<PFMLOutput::Particle>& particles, std::size_t nTrack = 2, std::size_t nCluster = 2) const {
      return PFMLOutput::parse(p4, classes, scores, trackEdges, clusterEdges, clusterWeights, nTrack, nCluster, particles);
    }
  };
}

int main() {
  int failures = 0;
  const auto check = [&failures](bool ok, const std::string& what) {
    if (!ok) {
      std::cout << "FAILED: " << what << std::endl;
      ++failures;
    }
  };
  std::vector<PFMLOutput::Particle> particles;

  {
    const Output out;
    const std::string error = out.parse(particles);
    check(error.empty(), "valid output rejected: " + error);
    check(particles.size() == 2, "valid output: 2 particles");
    if (particles.size() == 2) {
      check(particles[0].tracks == std::vector<std::size_t>{1}, "charged particle has track 1");
      check(particles[0].clusters.size() == 1 && particles[0].clusters[0].first == 0 &&
            particles[0].clusters[0].second == 0.4f, "charged particle has 40% of cluster 0");
      check(particles[1].tracks.empty(), "neutral particle has no track");
      check(particles[1].clusters.size() == 2, "neutral particle has 2 clusters");
      check(particles[0].pt == 10000.f && particles[0].mass == 140.f, "p4 of particle 0");
      check(particles[1].classId == 3 && particles[1].score == 0.8f, "class and score of particle 1");
    }
  }
  {
    Output out;  // no particles at all is valid
    out.p4.clear(); out.classes.clear(); out.scores.clear();
    out.trackEdges.clear(); out.clusterEdges.clear(); out.clusterWeights.clear();
    check(out.parse(particles).empty() && particles.empty(), "empty output accepted");
  }
  {
    Output out;
    out.p4.pop_back();
    check(!out.parse(particles).empty(), "p4 length not a multiple of 4 rejected");
  }
  {
    Output out;
    out.classes.pop_back();
    check(!out.parse(particles).empty(), "class length != particles rejected");
  }
  {
    Output out;
    out.scores.push_back(0.f);
    check(!out.parse(particles).empty(), "score length != particles rejected");
  }
  {
    Output out;
    out.clusterWeights.pop_back();
    check(!out.parse(particles).empty(), "weight length != cluster edges rejected");
  }
  {
    Output out;
    out.trackEdges = {0, 2};
    check(!out.parse(particles).empty(), "track index out of range rejected");
  }
  {
    Output out;
    out.clusterEdges[0] = 2;
    check(!out.parse(particles).empty(), "particle index out of range rejected");
  }
  {
    Output out;
    out.p4[0] = std::numeric_limits<float>::quiet_NaN();
    check(!out.parse(particles).empty(), "NaN pt rejected");
  }
  {
    Output out;
    out.p4[2] = std::numeric_limits<float>::infinity();
    check(!out.parse(particles).empty(), "infinite phi rejected");
  }
  {
    Output out;
    out.clusterWeights[1] = 1.5f;
    check(!out.parse(particles).empty(), "weight above 1 rejected");
  }
  {
    Output out;
    out.clusterWeights[1] = -0.1f;
    check(!out.parse(particles).empty(), "negative weight rejected");
  }
  {
    Output out;  // a third particle without edges
    out.p4.insert(out.p4.end(), {1000.f, 0.f, 0.f, 0.f});
    out.classes.push_back(0);
    out.scores.push_back(0.5f);
    check(!out.parse(particles).empty(), "particle without edges rejected");
  }

  std::cout << (failures == 0 ? "PFMLOutput_test: all checks passed" : "PFMLOutput_test: failures") << std::endl;
  return failures == 0 ? 0 : 1;
}
