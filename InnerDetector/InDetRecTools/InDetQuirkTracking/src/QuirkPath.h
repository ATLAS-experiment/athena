/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
// Closed form motion of a quirk pair bound by an infracolour string of constant
// tension, with no magnetic field and no energy loss.
//
// In the pair rest frame each quirk moves along one line under a constant
// force, so its worldline is a hyperbola. The lab position is the exact boost
// of that motion,
//
//     pos(t) = vertex + D t + s u(t) W,
//
// with t the rest frame time, D and W constant vectors, s = +1 for the first
// quirk and -1 for the second, and u a periodic waveform.
//
// The trajectory depends on p/m and sigma/m only, so the mass is an input.
#ifndef INDETQUIRKTRACKING_QUIRKPATH_H
#define INDETQUIRKTRACKING_QUIRKPATH_H

#include <algorithm>
#include <cmath>
#include <limits>
#include "QuirkDual.h"

namespace InDet::QuirkFit {

template <class T>
using Vec3 = Eigen::Matrix<T, 3, 1>;

// The half oscillation containing a rest frame time. Held fixed while the
// gradient is taken.
struct Phase {
  double nper{0.0};   // completed periods before t
  int branch{0};      // 0: the first half, string pulling back; 1: the second
};

template <class T>
struct PairKin {
  bool ok{false};
  T sigma{}, m{}, p0{}, E0{}, tau{}, amp{};
  Vec3<T> d{Vec3<T>::Zero()};   // drift per unit rest frame time
  Vec3<T> w{Vec3<T>::Zero()};   // oscillation direction, boost stretched
};

// Bounds on a trial point, far beyond any pair that reaches the detector and
// small enough that positions and distances stay well inside double range.
constexpr double MAX_GAMMA = 1.0e4;
constexpr double MAX_AMPLITUDE_MM = 1.0e6;

// par: p1 (GeV, 3), p2 (GeV, 3), log10 sigma (MeV/mm). mass in MeV.
template <class T>
inline PairKin<T> buildKin(const T* par, double mass) {
  using std::sqrt;
  PairKin<T> K;
  // A non finite parameter makes everything downstream non finite.
  for (int i = 0; i < NP; ++i)
    if (!std::isfinite(value(par[i]))) return K;

  const Vec3<T> p1(par[0]*T(1000.0), par[1]*T(1000.0), par[2]*T(1000.0));
  const Vec3<T> p2(par[3]*T(1000.0), par[4]*T(1000.0), par[5]*T(1000.0));
  K.sigma = pow10(par[6]);
  K.m = T(mass);

  const T m2 = K.m*K.m;
  const T e1 = sqrt(p1.squaredNorm() + m2);
  const T esum = e1 + sqrt(p2.squaredNorm() + m2);
  if (value(esum) <= 0.0) return K;
  const Vec3<T> b = (p1 + p2)/esum;
  const T b2 = b.squaredNorm();
  if (!(value(b2) > 1.0e-12) || value(b2) >= 1.0) return K;
  const T gam = T(1.0)/sqrt(T(1.0) - b2);
  if (!(value(gam) < MAX_GAMMA)) return K;
  const T k = (gam - T(1.0))/b2;

  // quirk 1 boosted into the pair rest frame
  const Vec3<T> r = p1 + (k*b.dot(p1) - gam*e1)*b;
  const T p02 = r.squaredNorm();
  if (!(value(p02) > 0.0)) return K;
  K.p0 = sqrt(p02);
  const Vec3<T> n = r/K.p0;
  K.E0 = sqrt(p02 + m2);
  K.tau = T(4.0)*K.p0/K.sigma;
  K.amp = (K.E0 - K.m)/K.sigma;
  K.d = gam*b;
  K.w = n + (k*n.dot(b))*b;
  K.ok = std::isfinite(value(K.tau)) && value(K.tau) > 0.0 &&
         value(K.amp) < MAX_AMPLITUDE_MM;
  return K;
}

// The branch a rest frame time falls in.
inline Phase phaseOf(double t, const PairKin<double>& K) {
  Phase ph;
  ph.nper = std::floor(t/K.tau);
  ph.branch = ((t - ph.nper*K.tau)*K.sigma <= 2.0*K.p0) ? 0 : 1;
  return ph;
}

// u and its time derivative, for a given branch.
template <class T>
inline void waveform(const PairKin<T>& K, const T& t, const Phase& ph,
                     T& u, T& udot) {
  using std::sqrt;
  const T q = (t - T(ph.nper)*K.tau)*K.sigma;   // the phase, in momentum units
  const T pm = (ph.branch == 0) ? (K.p0 - q) : (q - T(3.0)*K.p0);
  const T e = sqrt(pm*pm + K.m*K.m);
  const T a = (K.E0 - e)/K.sigma;
  u = (ph.branch == 0) ? a : -a;
  udot = pm/e;                                  // the same on both branches
}

// d(udot)/dt
inline double waveformAccel(const PairKin<double>& K, double t, const Phase& ph) {
  const double q = (t - ph.nper*K.tau)*K.sigma;
  const double pm = (ph.branch == 0) ? (K.p0 - q) : (q - 3.0*K.p0);
  const double e = std::sqrt(pm*pm + K.m*K.m);
  return ((ph.branch == 0) ? -K.sigma : K.sigma)*K.m*K.m/(e*e*e);
}

// Position and velocity of quirk s at rest frame time t.
template <class T>
inline Vec3<T> posAt(const PairKin<T>& K, const Eigen::Vector3d& vtx, double s,
                     const T& t, const Phase& ph) {
  T u, ud;
  waveform(K, t, ph, u, ud);
  return vtx.cast<T>() + K.d*t + K.w*(T(s)*u);
}
template <class T>
inline Vec3<T> velAt(const PairKin<T>& K, double s, const T& t, const Phase& ph) {
  T u, ud;
  waveform(K, t, ph, u, ud);
  return K.d + K.w*(T(s)*ud);
}

// The rest frame time after which the pair is certainly outside a cylinder of
// radius rMax and half length zMax, since the drift is monotonic and the
// oscillation is bounded. Capped at nPeriodMax periods.
inline double timeToLeave(const PairKin<double>& K, const Eigen::Vector3d& vtx,
                          double rMax, double zMax, double nPeriodMax) {
  const double dT = std::hypot(K.d[0], K.d[1]);
  const double wT = std::hypot(K.w[0], K.w[1]);
  constexpr double INF = std::numeric_limits<double>::infinity();
  const double tr = (dT > 1.0e-12)
      ? (rMax + std::hypot(vtx.x(), vtx.y()) + K.amp*wT)/dT : INF;
  const double tz = (std::fabs(K.d[2]) > 1.0e-12)
      ? (zMax + std::fabs(vtx.z()) + K.amp*std::fabs(K.w[2]))/std::fabs(K.d[2]) : INF;
  const double t = std::min({tr, tz, nPeriodMax*K.tau});
  return std::isfinite(t) ? t : nPeriodMax*K.tau;
}

}  // namespace InDet::QuirkFit
#endif
