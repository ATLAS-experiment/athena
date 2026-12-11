/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
#ifndef INDETQUIRKTRACKING_IQUIRKTRACKFINDERTOOL_H
#define INDETQUIRKTRACKING_IQUIRKTRACKFINDERTOOL_H

#include <vector>
#include "GaudiKernel/IAlgTool.h"
#include "GeoPrimitives/GeoPrimitives.h"
#include "xAODTracking/TrackParticleContainer.h"

namespace InDet {

  /**
   * One space point, reduced to the quantities the fit requires.
   *
   * For a strip space point the position along the strip is obtained by
   * assuming a helix originating at the beamspot, which does not hold for a
   * quirk. halfStripLength is available as the uncertainty along
   * stripDirection.
   */
  struct QuirkSpacePoint {
    Amg::Vector3D position{0., 0., 0.};      ///< global position, mm
    Amg::Vector3D stripDirection{0., 0., 0.};///< unit vector along the strip, strips only
    double varR{1.};                         ///< transverse variance, mm^2
    double varZ{1.};                         ///< longitudinal variance, mm^2
    double halfStripLength{0.};              ///< mm, 0 for pixels
    bool isStrip{false};
  };

  /// Outcome of one pair fit. Momenta are MeV, to match the xAOD EDM.
  struct QuirkFitResult {
    bool converged{false};
    Amg::Vector3D p1{0., 0., 0.};
    Amg::Vector3D p2{0., 0., 0.};
    double chi2{-1.};
    int ndof{0};
    double meanResidual1{-1.};               ///< mm, plain distance to the curve
    double meanResidual2{-1.};
    unsigned int nTrajectorySamples{0};
    unsigned int nIterations{0};
    int status{-1};                          ///< Minuit2 status code
  };

  /**
   * Fit the quirk pair trajectory to two sets of space points and emit the
   * pair as TrackParticles.
   */
  class IQuirkTrackFinderTool : virtual public IAlgTool {
  public:
    DeclareInterfaceID(IQuirkTrackFinderTool, 1, 0);

    /// Fit one pair and append two TrackParticles to @p container. Returns
    /// SUCCESS even when the fit does not converge; inspect
    /// @p result.converged.
    virtual StatusCode findQuirkTracks(const std::vector<QuirkSpacePoint>& sp1,
                                       const std::vector<QuirkSpacePoint>& sp2,
                                       const Amg::Vector3D& vertexMm,
                                       int pdgId1, int pdgId2,
                                       xAOD::TrackParticleContainer& container,
                                       QuirkFitResult& result) const = 0;

    /// Trajectory sampled at given momenta, for use by an
    /// IQuirkCandidateSelectorTool before any fit is performed.
    virtual StatusCode sampleTrajectories(const Amg::Vector3D& p1MeV,
                                          const Amg::Vector3D& p2MeV,
                                          const Amg::Vector3D& vertexMm,
                                          std::vector<Amg::Vector3D>& path1,
                                          std::vector<Amg::Vector3D>& path2) const = 0;
  };

}  // namespace InDet

#endif
