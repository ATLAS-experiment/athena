/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "InDetQuirkTracking/QuirkTrajectory.h"

#include <cmath>
#include <limits>

namespace {

  /// Boost a 4-vector into the rest frame of P.
  void boostToRest(const double p[4], const double P[4], double out[4]) {
    const double bx = -P[0] / P[3], by = -P[1] / P[3], bz = -P[2] / P[3];
    const double b2 = bx * bx + by * by + bz * bz;
    if (b2 <= 0.0) {
      for (int i = 0; i < 4; ++i) out[i] = p[i];
      return;
    }
    const double g = 1.0 / std::sqrt(1.0 - b2);
    const double bp = bx * p[0] + by * p[1] + bz * p[2];
    const double k = (g - 1.0) / b2;
    out[0] = p[0] + k * bp * bx + g * bx * p[3];
    out[1] = p[1] + k * bp * by + g * by * p[3];
    out[2] = p[2] + k * bp * bz + g * bz * p[3];
    out[3] = g * (p[3] + bp);
  }

}  // namespace

namespace InDet::QuirkFit {

  bool traceThroughVolume(const Amg::Vector3D& p1GeV, const Amg::Vector3D& p2GeV,
                          double massGeV, double lambdaEv,
                          const Amg::Vector3D& vertexMm,
                          double rMaxMm, double zMaxMm,
                          double targetStepMm, int maxSamples,
                          std::vector<Amg::Vector3D>& path1,
                          std::vector<Amg::Vector3D>& path2) {
    path1.clear();
    path2.clear();
    if (massGeV <= 0. || lambdaEv <= 0. || targetStepMm <= 0. || maxSamples < 2)
      return false;

    const double e1 = std::sqrt(p1GeV.squaredNorm() + massGeV * massGeV);
    const double e2 = std::sqrt(p2GeV.squaredNorm() + massGeV * massGeV);
    const double P[4] = {p1GeV.x() + p2GeV.x(), p1GeV.y() + p2GeV.y(),
                         p1GeV.z() + p2GeV.z(), e1 + e2};
    if (P[3] <= 0.) return false;

    const double p1four[4] = {p1GeV.x(), p1GeV.y(), p1GeV.z(), e1};
    double q[4];
    boostToRest(p1four, P, q);
    const double p0 = std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]);
    if (p0 <= 0.) return false;
    const double n[3] = {q[0] / p0, q[1] / p0, q[2] / p0};

    const double F = (lambdaEv * 1.0e-9) * (lambdaEv * 1.0e-9);
    const double tau = 4.0 * p0 / F;
    const double E0 = std::sqrt(p0 * p0 + massGeV * massGeV);

    const double bx = P[0] / P[3], by = P[1] / P[3], bz = P[2] / P[3];
    const double b2 = bx * bx + by * by + bz * bz;
    if (b2 >= 1.0) return false;
    const double beta = std::sqrt(b2);
    const double g = 1.0 / std::sqrt(1.0 - b2);
    const double kb = (b2 > 0.) ? (g - 1.0) / b2 : 0.;

    // Step in rest frame time giving the requested lab spacing. The lab
    // speed is at most gamma(1+beta) in these units.
    const double dt = targetStepMm / (g * (1.0 + beta) * HBARC_GEV_MM);

    // Rest frame half amplitude and the escape margin it implies.
    const double ampMm = (E0 - massGeV) / F * HBARC_GEV_MM;
    const double escapeMm = std::sqrt(rMaxMm * rMaxMm + zMaxMm * zMaxMm)
                          + g * ampMm;

    path1.reserve(1024);
    path2.reserve(1024);

    for (int i = 0; i < maxSamples; ++i) {
      const double t = dt * i;

      // Once the centre of mass displacement exceeds the escape margin,
      // neither quirk can return to the volume.
      const double cmMm = g * beta * t * HBARC_GEV_MM;
      if (cmMm > escapeMm) break;

      const double ph = std::fmod(t, tau) * F;
      double x = 0.;
      if (ph <= 2.0 * p0) {
        const double p = p0 - ph;
        x = (E0 - std::sqrt(p * p + massGeV * massGeV)) / F;
      } else {
        const double p = ph - 3.0 * p0;
        x = -(E0 - std::sqrt(p * p + massGeV * massGeV)) / F;
      }

      for (int which = 0; which < 2; ++which) {
        const double sgn = (which == 0) ? +1.0 : -1.0;
        const double rx = sgn * x * n[0], ry = sgn * x * n[1], rz = sgn * x * n[2];
        const double bdotx = bx * rx + by * ry + bz * rz;
        const Amg::Vector3D pt(
            (rx + kb * bdotx * bx + g * bx * t) * HBARC_GEV_MM + vertexMm.x(),
            (ry + kb * bdotx * by + g * by * t) * HBARC_GEV_MM + vertexMm.y(),
            (rz + kb * bdotx * bz + g * bz * t) * HBARC_GEV_MM + vertexMm.z());
        if (which == 0) path1.push_back(pt);
        else            path2.push_back(pt);
      }
    }
    return path1.size() >= 2 && path2.size() >= 2;
  }

  Amg::Vector3D residualToPolyline(const Amg::Vector3D& hit,
                                   const std::vector<Amg::Vector3D>& path) {
    Amg::Vector3D best(0.0, 0.0, 0.0);
    double bestD2 = std::numeric_limits<double>::max();
    if (path.size() < 2) return best;
    for (size_t i = 0; i + 1 < path.size(); ++i) {
      const Amg::Vector3D ab = path[i + 1] - path[i];
      const double den = std::max(ab.squaredNorm(), 1e-12);
      double t = (hit - path[i]).dot(ab) / den;
      t = std::min(1.0, std::max(0.0, t));
      const Amg::Vector3D diff = hit - (path[i] + t * ab);
      const double d2 = diff.squaredNorm();
      if (d2 < bestD2) { bestD2 = d2; best = diff; }
    }
    return best;
  }

}  // namespace InDet::QuirkFit
