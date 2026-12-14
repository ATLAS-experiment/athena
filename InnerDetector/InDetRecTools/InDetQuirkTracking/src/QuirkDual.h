/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
// Forward mode automatic differentiation over the fit parameters, for an exact
// Jacobian.
#ifndef INDETQUIRKTRACKING_QUIRKDUAL_H
#define INDETQUIRKTRACKING_QUIRKDUAL_H

#include <algorithm>
#include <cmath>
#include <Eigen/Core>

namespace InDet::QuirkFit {

// p1 and p2 in GeV, then log10 of the string tension in MeV/mm
constexpr int NP = 7;
using Par = Eigen::Matrix<double, NP, 1>;

struct Dual {
  double v{0.0};
  double d[NP]{};

  Dual() = default;
  Dual(double value) : v(value) {}                 // a constant: zero gradient
  static Dual var(double value, int i) {           // the i-th free parameter
    Dual x(value);
    x.d[i] = 1.0;
    return x;
  }
};

inline Dual operator+(const Dual& a, const Dual& b) {
  Dual r(a.v + b.v);
  for (int i = 0; i < NP; ++i) r.d[i] = a.d[i] + b.d[i];
  return r;
}
inline Dual operator-(const Dual& a, const Dual& b) {
  Dual r(a.v - b.v);
  for (int i = 0; i < NP; ++i) r.d[i] = a.d[i] - b.d[i];
  return r;
}
inline Dual operator-(const Dual& a) {
  Dual r(-a.v);
  for (int i = 0; i < NP; ++i) r.d[i] = -a.d[i];
  return r;
}
inline Dual operator*(const Dual& a, const Dual& b) {
  Dual r(a.v*b.v);
  for (int i = 0; i < NP; ++i) r.d[i] = a.d[i]*b.v + a.v*b.d[i];
  return r;
}
inline Dual operator/(const Dual& a, const Dual& b) {
  const double inv = 1.0/b.v;
  Dual r(a.v*inv);
  for (int i = 0; i < NP; ++i) r.d[i] = (a.d[i]*b.v - a.v*b.d[i])*inv*inv;
  return r;
}

inline Dual sqrt(const Dual& a) {
  const double s = std::sqrt(a.v);
  Dual r(s);
  const double c = (s > 0.0) ? 0.5/s : 0.0;
  for (int i = 0; i < NP; ++i) r.d[i] = a.d[i]*c;
  return r;
}

// The minimiser can walk the exponent far outside any sensible range, where
// pow would overflow. Saturating keeps the value finite; such a point is
// rejected on its chi2.
inline double clampExp(double a) {
  constexpr double MAX = 150.0;
  if (std::isnan(a)) return 0.0;
  return std::clamp(a, -MAX, MAX);
}
inline double pow10(double a) { return std::pow(10.0, clampExp(a)); }
inline Dual pow10(const Dual& a) {
  Dual r(pow10(a.v));
  const double c = r.v*2.302585092994046;          // d(10^x)/dx = ln(10) 10^x
  for (int i = 0; i < NP; ++i) r.d[i] = a.d[i]*c;
  return r;
}

inline double value(const Dual& a) { return a.v; }
inline double value(double a) { return a; }

}  // namespace InDet::QuirkFit

namespace Eigen {
// Lets Eigen::Matrix carry Dual, so the trajectory is written as vector
// expressions and the gradient still propagates.
template <>
struct NumTraits<InDet::QuirkFit::Dual> : NumTraits<double> {
  using Real = InDet::QuirkFit::Dual;
  using NonInteger = InDet::QuirkFit::Dual;
  using Nested = InDet::QuirkFit::Dual;
  enum {
    IsComplex = 0,
    IsInteger = 0,
    IsSigned = 1,
    RequireInitialization = 1,
    ReadCost = 1,
    AddCost = 2*InDet::QuirkFit::NP,
    MulCost = 4*InDet::QuirkFit::NP
  };
};
}  // namespace Eigen
#endif
