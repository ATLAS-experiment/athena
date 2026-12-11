/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
// Starting points constructed from the space point positions.
//
// The pair moves in a plane through the vertex: in its rest frame the motion
// is along one line, and the boost adds one more direction. A singular value
// decomposition of the vertex relative positions of both quirks gives that
// plane, and the direction of largest spread is the drift axis. The
// oscillation period aliases between hits, so the tension is scanned instead.
#ifndef INDETQUIRKTRACKING_QUIRKSEED_H
#define INDETQUIRKTRACKING_QUIRKSEED_H

#include <algorithm>
#include <cmath>
#include <Eigen/Geometry>
#include <Eigen/SVD>
#include <vector>
#include "QuirkResiduals.h"

namespace InDet::QuirkFit {

struct Geometry {
  // Right singular vectors, ordered by decreasing singular value, oriented so
  // the drift points along the motion and the transverse axis towards the side
  // the first quirk starts on. normal = drift x transverse.
  Eigen::Vector3d drift{Eigen::Vector3d::Zero()};
  Eigen::Vector3d transverse{Eigen::Vector3d::Zero()};
  Eigen::Vector3d normal{Eigen::Vector3d::Zero()};
  // The singular values over sqrt(N): RMS distance from the vertex along each
  // of the three axes, mm.
  Eigen::Vector3d rms{Eigen::Vector3d::Zero()};
  double a_perp{0.0};    // 90% quantile of the distance from the drift axis, mm
  bool ok{false};
};

inline Geometry geometry(const Event& ev) {
  Geometry G;
  const Eigen::Index n1 = ev.hits1.size(), N = n1 + ev.hits2.size();
  if (N < 6) return G;

  Eigen::Matrix<double, Eigen::Dynamic, 3> X(N, 3);
  Eigen::Index row = 0;
  for (const Hit& h : ev.hits1) X.row(row++) = (h.pos - ev.vertex).transpose();
  for (const Hit& h : ev.hits2) X.row(row++) = (h.pos - ev.vertex).transpose();

  const Eigen::JacobiSVD<Eigen::Matrix<double, Eigen::Dynamic, 3>> svd(
      X, Eigen::ComputeFullV);
  const Eigen::Matrix3d& V = svd.matrixV();
  G.rms = svd.singularValues()/std::sqrt(double(N));

  G.drift = V.col(0);
  if ((X*G.drift).sum() < 0.0) G.drift = -G.drift;
  G.transverse = V.col(1);
  Eigen::Index i0 = 0;     // the first quirk's innermost hit
  X.topRows(n1).leftCols(2).rowwise().squaredNorm().minCoeff(&i0);
  if (X.row(i0).dot(G.transverse) < 0.0) G.transverse = -G.transverse;
  G.normal = G.drift.cross(G.transverse);

  std::vector<double> e(N);
  Eigen::VectorXd::Map(e.data(), N) = (X*G.transverse).cwiseAbs();
  std::sort(e.begin(), e.end());
  const double pos = 0.9*double(N - 1);
  const std::size_t lo = std::size_t(pos), hi = std::min(lo + 1, e.size() - 1);
  G.a_perp = e[lo] + (pos - double(lo))*(e[hi] - e[lo]);
  G.ok = true;
  return G;
}

// A trial tension and boost, plus the measured geometry, fix the momenta.
// With the oscillation direction at angle phi from the drift axis,
// tan(phi) = tan(theta*)/gamma fixes theta*, and the measured excursion then
// fixes gamma* through A sin(theta*) = A_perp and A = (gamma* - 1) m / sigma.
inline Par parFromGeometry(const Geometry& G, double log10_sigma, double gb,
                           double m0, double phi_osc) {
  const double sigma = std::pow(10.0, log10_sigma);
  const double gam = std::sqrt(1.0 + gb*gb);
  const double beta = gb/gam;
  const double th = std::atan2(gam*std::sin(phi_osc), std::cos(phi_osc));
  const double A = G.a_perp/std::max(std::fabs(std::sin(th)), 0.05);
  const double gstar = 1.0 + A*sigma/m0;
  const double pstar = m0*std::sqrt(std::max(gstar*gstar - 1.0, 1.0e-8));
  const double estar = std::hypot(pstar, m0);
  const Eigen::Vector3d axis = std::cos(th)*G.drift + std::sin(th)*G.transverse;
  const Eigen::Vector3d b = beta*G.drift;
  const double k = (gam - 1.0)/(beta*beta);

  Par p;
  for (int q = 0; q < 2; ++q) {
    const Eigen::Vector3d prest = ((q == 0) ? pstar : -pstar)*axis;
    p.segment<3>(3*q) = (prest + (k*prest.dot(b) + gam*estar)*b)/1000.0;
  }
  p[6] = log10_sigma;
  return p;
}

}  // namespace InDet::QuirkFit
#endif
