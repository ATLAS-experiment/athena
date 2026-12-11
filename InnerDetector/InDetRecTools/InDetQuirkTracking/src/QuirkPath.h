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
  Eigen::Matrix<T, 3, 1> d{Eigen::Matrix<T, 3, 1>::Zero()};   // drift per unit rest frame time
  Eigen::Matrix<T, 3, 1> w{Eigen::Matrix<T, 3, 1>::Zero()};   // oscillation direction, boost stretched
  T nb{};                       // nhat . beta
};

// par: p1 (GeV, 3), p2 (GeV, 3), log10 sigma (MeV/mm), optionally log10 m (MeV)
template <class T>
inline PairKin<T> buildKin(const T* par, int np, double massFixed) {
  using std::sqrt;
  PairKin<T> K;
  // A non finite parameter makes everything downstream non finite, so stop
  // here and leave K.ok false.
  for (int i = 0; i < np; ++i)
    if (!std::isfinite(value(par[i]))) return K;

  Eigen::Matrix<T, 3, 1> p1, p2;
  p1 << par[0]*T(1000.0), par[1]*T(1000.0), par[2]*T(1000.0);
  p2 << par[3]*T(1000.0), par[4]*T(1000.0), par[5]*T(1000.0);
  K.sigma = pow10(par[6]);
  K.m = (np > 7) ? pow10(par[7]) : T(massFixed);

  const T m2 = K.m*K.m;
  const T e1 = sqrt(p1.squaredNorm() + m2);
  const T esum = e1 + sqrt(p2.squaredNorm() + m2);
  if (value(esum) <= 0.0) return K;
  const Eigen::Matrix<T, 3, 1> b = (p1 + p2)/esum;
  const T b2 = b.squaredNorm();
  if (!(value(b2) > 1.0e-12) || value(b2) >= 1.0) return K;
  K.gam = T(1.0)/sqrt(T(1.0) - b2);
  const T k = (K.gam - T(1.0))/b2;

  // quirk 1 boosted into the pair rest frame
  const Eigen::Matrix<T, 3, 1> r = p1 + (k*b.dot(p1) - K.gam*e1)*b;
  const T p02 = r.squaredNorm();
  if (!(value(p02) > 0.0)) return K;
  K.p0 = sqrt(p02);
  const Eigen::Matrix<T, 3, 1> n = r/K.p0;
  K.E0 = sqrt(p02 + m2);
  K.tau = T(4.0)*K.p0/K.sigma;
  K.amp = (K.E0 - K.m)/K.sigma;
  K.nb = n.dot(b);

  K.d = K.gam*b;
  K.w = n + (k*K.nb)*b;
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
