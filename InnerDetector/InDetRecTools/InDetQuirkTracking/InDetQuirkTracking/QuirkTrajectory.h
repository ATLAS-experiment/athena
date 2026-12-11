/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
#ifndef INDETQUIRKTRACKING_QUIRKTRAJECTORY_H
#define INDETQUIRKTRACKING_QUIRKTRAJECTORY_H

#include <vector>
#include "GeoPrimitives/GeoPrimitives.h"

/**
 * Closed-form quirk trajectory.
 *
 * A quirk pair is bound by an infracolour string of constant tension
 * F = Lambda^2. In the pair rest frame the motion is one dimensional under a
 * constant force, so the worldline is a hyperbola and the laboratory
 * trajectory is that hyperbola boosted along the pair momentum.
 *
 * No magnetic field and no dE/dx. The trajectory depends on p/m and
 * m/Lambda^2 only, so the mass and Lambda are both inputs here.
 */
namespace InDet::QuirkFit {

  /// mm per GeV^-1
  constexpr double HBARC_GEV_MM = 1.9732705e-13;
  constexpr double MEV_TO_GEV = 1.0e-3;

  /**
   * Trace both quirks through a detector volume.
   *
   * Sampling continues until the pair has left the volume, with a step
   * uniform in laboratory distance. The stopping condition is exact: no point
   * of either trajectory deviates from the centre of mass by more than
   * gamma * A, with A = Tstar / Lambda^2 the rest frame half amplitude. At low
   * Lambda a quirk may leave the volume and re-enter.
   *
   * @param rMaxMm,zMaxMm   volume to cover, mm
   * @param targetStepMm    lab-frame spacing between samples, mm
   * @param maxSamples      backstop against a pathological parameter point
   * @return false if the pair is degenerate or the step cannot be formed
   */
  bool traceThroughVolume(const Amg::Vector3D& p1GeV, const Amg::Vector3D& p2GeV,
                          double massGeV, double lambdaEv,
                          const Amg::Vector3D& vertexMm,
                          double rMaxMm, double zMaxMm,
                          double targetStepMm, int maxSamples,
                          std::vector<Amg::Vector3D>& path1,
                          std::vector<Amg::Vector3D>& path2);

  /// Residual vector from the closest point on the polyline to the hit. The
  /// distance is taken to the segments rather than to the sample points, so
  /// the discretisation error is the sagitta h^2/8R rather than the spacing h.
  Amg::Vector3D residualToPolyline(const Amg::Vector3D& hit,
                                   const std::vector<Amg::Vector3D>& path);

}  // namespace InDet::QuirkFit

#endif
