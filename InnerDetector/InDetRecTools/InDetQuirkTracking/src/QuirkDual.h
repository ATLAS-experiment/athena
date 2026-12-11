/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
// Forward mode automatic differentiation over a fixed number of parameters.
// Used because a finite difference gradient does not converge on this chi2
// surface.
#ifndef INDETQUIRKTRACKING_QUIRKDUAL_H
#define INDETQUIRKTRACKING_QUIRKDUAL_H

#include <cmath>
#include <cstddef>
#include <Eigen/Core>
#include <Eigen/Geometry>

namespace InDet::QuirkFit {

constexpr int NPMAX = 8;   // p1 (3), p2 (3), log10 sigma, log10 m

struct Dual {
  double v{0.0};
  double d[NPMAX]{};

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
  for (int i = 0; i < NPMAX; ++i) r.d[i] = a.d[i] + b.d[i];
  return r;
}
inline Dual operator-(const Dual& a, const Dual& b) {
  Dual r(a.v - b.v);
  for (int i = 0; i < NPMAX; ++i) r.d[i] = a.d[i] - b.d[i];
  return r;
}
inline Dual operator-(const Dual& a) {
  Dual r(-a.v);
  for (int i = 0; i < NPMAX; ++i) r.d[i] = -a.d[i];
  return r;
}
inline Dual operator*(const Dual& a, const Dual& b) {
  Dual r(a.v * b.v);
  for (int i = 0; i < NPMAX; ++i) r.d[i] = a.d[i]*b.v + a.v*b.d[i];
  return r;
}
inline Dual operator/(const Dual& a, const Dual& b) {
  const double inv = 1.0 / b.v;
  Dual r(a.v * inv);
  const double inv2 = inv * inv;
  for (int i = 0; i < NPMAX; ++i) r.d[i] = (a.d[i]*b.v - a.v*b.d[i]) * inv2;
  return r;
}
inline Dual& operator+=(Dual& a, const Dual& b) { a = a + b; return a; }
inline Dual& operator-=(Dual& a, const Dual& b) { a = a - b; return a; }
inline Dual& operator*=(Dual& a, const Dual& b) { a = a * b; return a; }

inline Dual sqrt(const Dual& a) {
  const double s = std::sqrt(a.v);
  Dual r(s);
  const double c = (s > 0.0) ? 0.5 / s : 0.0;
  for (int i = 0; i < NPMAX; ++i) r.d[i] = a.d[i] * c;
  return r;
}
// The minimiser can walk the exponent far outside any sensible range, where
// pow would overflow. Saturating keeps the value finite; such a point is
// rejected downstream on its chi2.
constexpr double POW10_MAX = 150.0;

inline double clampExp(double a) {
  if (!(a == a)) return 0.0;               // NaN
  return (a > POW10_MAX) ? POW10_MAX : ((a < -POW10_MAX) ? -POW10_MAX : a);
}

inline Dual pow10(const Dual& a) {
  const double e = std::pow(10.0, clampExp(a.v));
  const double c = e * 2.302585092994046;          // ln 10
  Dual r(e);
  for (int i = 0; i < NPMAX; ++i) r.d[i] = a.d[i] * c;
  return r;
}
inline Dual abs(const Dual& a) { return (a.v < 0.0) ? -a : a; }
inline double abs(double a) { return std::fabs(a); }

inline double value(const Dual& a) { return a.v; }
inline double value(double a) { return a; }

inline double pow10(double a) { return std::pow(10.0, clampExp(a)); }

inline bool operator<(const Dual& a, const Dual& b) { return a.v < b.v; }
inline bool operator>(const Dual& a, const Dual& b) { return a.v > b.v; }
inline bool operator<=(const Dual& a, const Dual& b) { return a.v <= b.v; }
inline bool operator>=(const Dual& a, const Dual& b) { return a.v >= b.v; }

}  // namespace InDet::QuirkFit

namespace Eigen {
// Lets Eigen::Matrix carry Dual, so the trajectory can be written as vector
// expressions and the gradient still propagates through dot, cross and norm.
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
    AddCost = 2*InDet::QuirkFit::NPMAX,
    MulCost = 4*InDet::QuirkFit::NPMAX
  };
};
}  // namespace Eigen
#endif
