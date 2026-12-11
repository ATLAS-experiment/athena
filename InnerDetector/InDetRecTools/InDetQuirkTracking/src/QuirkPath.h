/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
// Closed form motion of a quirk pair bound by an infracolour string, with no
// magnetic field and no energy loss.
//
// Writing the lab position as
//
//     pos(t) = vertex + D t + s u(t) W
//
// with D and W constant three vectors and u a scalar waveform, the radius is a
// scalar function of one variable and the layer crossings can be solved for
// directly.
#ifndef INDETQUIRKTRACKING_QUIRKPATH_H
#define INDETQUIRKTRACKING_QUIRKPATH_H

#include <cmath>
#include "QuirkDual.h"

namespace InDet::QuirkFit {

struct Vec3 { double x{0}, y{0}, z{0}; };

// The half oscillation containing a rest frame time. Held fixed while the
// gradient is taken.
struct Phase {
  double nper{0.0};   // completed periods before t
  int branch{0};      // 0: the first half, string pulling back; 1: the second
};

template <class T>
struct PairKin {
  bool ok{false};
  T sigma{}, m{}, p0{}, E0{}, tau{}, amp{}, gam{};
  T dx{}, dy{}, dz{};   // drift per unit rest frame time
  T wx{}, wy{}, wz{};   // oscillation direction, boost stretched
  T nb{};               // nhat . beta
};

// par: p1 (GeV, 3), p2 (GeV, 3), log10 sigma (MeV/mm), optionally log10 m (MeV)
template <class T>
inline PairKin<T> buildKin(const T* par, int np, double massFixed) {
  using std::sqrt;
  PairKin<T> K;
  T p1x = par[0]*T(1000.0), p1y = par[1]*T(1000.0), p1z = par[2]*T(1000.0);
  T p2x = par[3]*T(1000.0), p2y = par[4]*T(1000.0), p2z = par[5]*T(1000.0);
  K.sigma = pow10(par[6]);
  K.m = (np > 7) ? pow10(par[7]) : T(massFixed);

  T m2 = K.m*K.m;
  T e1 = sqrt(p1x*p1x + p1y*p1y + p1z*p1z + m2);
  T e2 = sqrt(p2x*p2x + p2y*p2y + p2z*p2z + m2);
  T esum = e1 + e2;
  if (value(esum) <= 0.0) return K;
  T bx = (p1x + p2x)/esum, by = (p1y + p2y)/esum, bz = (p2z + p1z)/esum;
  T b2 = bx*bx + by*by + bz*bz;
  if (!(value(b2) > 1.0e-12) || value(b2) >= 1.0) return K;
  K.gam = T(1.0)/sqrt(T(1.0) - b2);
  T k = (K.gam - T(1.0))/b2;

  T bp1 = bx*p1x + by*p1y + bz*p1z;
  T c = k*bp1 - K.gam*e1;
  T rx = p1x + c*bx, ry = p1y + c*by, rz = p1z + c*bz;
  T p02 = rx*rx + ry*ry + rz*rz;
  if (!(value(p02) > 0.0)) return K;
  K.p0 = sqrt(p02);
  T nx = rx/K.p0, ny = ry/K.p0, nz = rz/K.p0;
  K.E0 = sqrt(p02 + m2);
  K.tau = T(4.0)*K.p0/K.sigma;
  K.amp = (K.E0 - K.m)/K.sigma;
  K.nb = nx*bx + ny*by + nz*bz;

  K.dx = K.gam*bx; K.dy = K.gam*by; K.dz = K.gam*bz;
  T kn = k*K.nb;
  K.wx = nx + kn*bx; K.wy = ny + kn*by; K.wz = nz + kn*bz;
  K.ok = std::isfinite(value(K.tau)) && std::isfinite(value(K.amp)) &&
         value(K.tau) > 0.0;
  return K;
}

// The branch a rest frame time falls in.
inline Phase phaseOf(double t, const PairKin<double>& K) {
  Phase ph;
  ph.nper = std::floor(t / K.tau);
  double tloc = t - ph.nper*K.tau;
  ph.branch = (tloc*K.sigma <= 2.0*K.p0) ? 0 : 1;
  return ph;
}

// u and its time derivative, for a given branch.
template <class T>
inline void waveform(const PairKin<T>& K, const T& t, const Phase& ph,
                     T& u, T& udot) {
  using std::sqrt;
  T tloc = t - T(ph.nper)*K.tau;
  T q = tloc*K.sigma;                       // the phase, in momentum units
  T pm = (ph.branch == 0) ? (K.p0 - q) : (q - T(3.0)*K.p0);
  T e = sqrt(pm*pm + K.m*K.m);
  T a = (K.E0 - e)/K.sigma;
  u = (ph.branch == 0) ? a : -a;
  udot = pm/e;                              // identical on both branches
}

}  // namespace InDet::QuirkFit
#endif
