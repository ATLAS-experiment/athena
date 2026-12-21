/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef EFLOWREC_PFMLOUTPUT_H
#define EFLOWREC_PFMLOUTPUT_H

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

/**
The output contract of an ML particle flow model (PFMLTool), and its check.

A model returns a list of particles and two edge lists (COO) linking them to the
input rows (tracks, clusters):
  - PFML_PARTICLES_P4        : float [nP, 4]  (pT [MeV], eta, phi, mass [MeV])
  - PFML_PARTICLES_CLASS     : int64 [nP]     (-1 = none)
  - PFML_PARTICLES_SCORE     : float [nP]     (-1 = none)
  - PFML_TRACK_EDGES         : int64 [nEt, 2] ((particle, track) membership)
  - PFML_CLUSTER_EDGES       : int64 [nEc, 2] ((particle, cluster))
  - PFML_CLUSTER_EDGE_WEIGHT : float [nEc]    (fraction of the cluster's energy given to the particle)
The Triton client fills the data vectors but not their shapes, so the counts are
derived from the vector lengths. No Athena dependencies, so it can be unit tested.
*/
namespace PFMLOutput {

  constexpr const char* kP4           = "PFML_PARTICLES_P4";
  constexpr const char* kClass        = "PFML_PARTICLES_CLASS";
  constexpr const char* kScore        = "PFML_PARTICLES_SCORE";
  constexpr const char* kTrackEdges   = "PFML_TRACK_EDGES";
  constexpr const char* kClusterEdges = "PFML_CLUSTER_EDGES";
  constexpr const char* kClusterWeight = "PFML_CLUSTER_EDGE_WEIGHT";

  /** One model particle: its kinematics, class, score, and the rows of the
      tracks and clusters it is made of (each cluster with its energy fraction). */
  struct Particle {
    float pt = 0.f, eta = 0.f, phi = 0.f, mass = 0.f;
    int64_t classId = -1;
    float score = -1.f;
    std::vector<std::size_t> tracks;
    std::vector<std::pair<std::size_t, float> > clusters;
  };

  /** Check the model output against the contract and turn it into particles.
      Returns an empty string on success, else what is wrong (then `particles`
      is incomplete and must not be used). */
  inline std::string parse(const std::vector<float>& p4, const std::vector<int64_t>& classes,
                           const std::vector<float>& scores, const std::vector<int64_t>& trackEdges,
                           const std::vector<int64_t>& clusterEdges, const std::vector<float>& clusterWeights,
                           std::size_t nTrack, std::size_t nCluster, std::vector<Particle>& particles) {
    particles.clear();
    if (p4.size() % 4 != 0) return std::string(kP4) + " length " + std::to_string(p4.size()) + " is not a multiple of 4";
    const std::size_t nP = p4.size() / 4;
    if (classes.size() != nP) return std::string(kClass) + " length " + std::to_string(classes.size()) + " != " + std::to_string(nP) + " particles";
    if (scores.size() != nP) return std::string(kScore) + " length " + std::to_string(scores.size()) + " != " + std::to_string(nP) + " particles";
    if (trackEdges.size() % 2 != 0) return std::string(kTrackEdges) + " length is not a multiple of 2";
    if (clusterEdges.size() % 2 != 0) return std::string(kClusterEdges) + " length is not a multiple of 2";
    if (clusterWeights.size() != clusterEdges.size() / 2) return std::string(kClusterWeight) + " length != number of cluster edges";

    particles.resize(nP);
    for (std::size_t i = 0; i < nP; ++i) {
      Particle& p = particles[i];
      p.pt = p4[4 * i]; p.eta = p4[4 * i + 1]; p.phi = p4[4 * i + 2]; p.mass = p4[4 * i + 3];
      if (!std::isfinite(p.pt) || !std::isfinite(p.eta) || !std::isfinite(p.phi) || !std::isfinite(p.mass))
        return std::string(kP4) + " of particle " + std::to_string(i) + " is not finite";
      p.classId = classes[i];
      p.score = scores[i];
    }
    for (std::size_t e = 0; e < trackEdges.size() / 2; ++e) {
      const int64_t iP = trackEdges[2 * e], iT = trackEdges[2 * e + 1];
      if (iP < 0 || static_cast<std::size_t>(iP) >= nP || iT < 0 || static_cast<std::size_t>(iT) >= nTrack)
        return std::string(kTrackEdges) + " entry (" + std::to_string(iP) + ", " + std::to_string(iT) + ") out of range";
      particles[iP].tracks.push_back(static_cast<std::size_t>(iT));
    }
    for (std::size_t e = 0; e < clusterEdges.size() / 2; ++e) {
      const int64_t iP = clusterEdges[2 * e], iC = clusterEdges[2 * e + 1];
      if (iP < 0 || static_cast<std::size_t>(iP) >= nP || iC < 0 || static_cast<std::size_t>(iC) >= nCluster)
        return std::string(kClusterEdges) + " entry (" + std::to_string(iP) + ", " + std::to_string(iC) + ") out of range";
      const float w = clusterWeights[e];
      if (!std::isfinite(w) || w < 0.f || w > 1.f + 1e-5f)  // tolerance for rounding in the model's normalisation
        return std::string(kClusterWeight) + " " + std::to_string(w) + " is not a fraction in [0, 1]";
      particles[iP].clusters.emplace_back(static_cast<std::size_t>(iC), w);
    }
    for (std::size_t i = 0; i < nP; ++i) {
      if (particles[i].tracks.empty() && particles[i].clusters.empty())
        return "particle " + std::to_string(i) + " has no track or cluster edge";
    }
    return "";
  }

}

#endif
