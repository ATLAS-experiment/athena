/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
// Starting points constructed from the space point positions.
//
// The pair is planar, drifts along a line within that plane and oscillates
// about it. The plane, the drift axis and the transverse excursion follow from
// the principal axes of the positions. The oscillation period does not, since
// it aliases, so the tension is scanned instead.
#ifndef INDETQUIRKTRACKING_QUIRKSEED_H
#define INDETQUIRKTRACKING_QUIRKSEED_H

#include <algorithm>
#include <cmath>
#include <vector>
#include "QuirkModel.h"

namespace InDet::QuirkFit {

struct Geometry {
  double bhat[3], that[3], nplane[3];
  double a_perp{0.0};
  double s1{1.0};
  bool ok{false};
};

namespace detail {

// Eigenvectors of a symmetric 3x3 matrix by cyclic Jacobi, sorted by
// decreasing eigenvalue.
inline void eig3(double A[3][3], double V[3][3], double w[3]) {
  for (int i = 0; i < 3; ++i)
    for (int j = 0; j < 3; ++j) V[i][j] = (i == j) ? 1.0 : 0.0;
  for (int sweep = 0; sweep < 50; ++sweep) {
    double off = 0.0;
    for (int i = 0; i < 3; ++i)
      for (int j = i + 1; j < 3; ++j) off += A[i][j]*A[i][j];
    if (off < 1.0e-24) break;
    for (int p = 0; p < 2; ++p) {
      for (int q = p + 1; q < 3; ++q) {
        if (std::fabs(A[p][q]) < 1.0e-300) continue;
        const double theta = 0.5*(A[q][q] - A[p][p])/A[p][q];
        const double t = (theta >= 0.0 ? 1.0 : -1.0)
                         /(std::fabs(theta) + std::sqrt(theta*theta + 1.0));
        const double c = 1.0/std::sqrt(t*t + 1.0), s = t*c;
        for (int k = 0; k < 3; ++k) {
          const double akp = A[k][p], akq = A[k][q];
          A[k][p] = c*akp - s*akq;  A[k][q] = s*akp + c*akq;
        }
        for (int k = 0; k < 3; ++k) {
          const double apk = A[p][k], aqk = A[q][k];
          A[p][k] = c*apk - s*aqk;  A[q][k] = s*apk + c*aqk;
        }
        for (int k = 0; k < 3; ++k) {
          const double vkp = V[k][p], vkq = V[k][q];
          V[k][p] = c*vkp - s*vkq;  V[k][q] = s*vkp + c*vkq;
        }
      }
    }
  }
  for (int i = 0; i < 3; ++i) w[i] = A[i][i];
  int ord[3] = {0, 1, 2};
  std::sort(ord, ord + 3, [&](int a, int b) { return w[a] > w[b]; });
  double Vt[3][3], wt[3];
  for (int k = 0; k < 3; ++k) {
    wt[k] = w[ord[k]];
    for (int i = 0; i < 3; ++i) Vt[i][k] = V[i][ord[k]];
  }
  for (int k = 0; k < 3; ++k) {
    w[k] = wt[k];
    for (int i = 0; i < 3; ++i) V[i][k] = Vt[i][k];
  }
}

inline double quantile90(std::vector<double> v) {
  if (v.empty()) return 0.0;
  std::sort(v.begin(), v.end());
  const double pos = 0.9*double(v.size() - 1);
  const std::size_t lo = std::size_t(std::floor(pos));
  const std::size_t hi = std::min(lo + 1, v.size() - 1);
  const double f = pos - double(lo);
  return v[lo]*(1.0 - f) + v[hi]*f;
}

}  // namespace detail

inline Geometry geometry(const Event& ev) {
  using namespace detail;
  Geometry G;
  const std::size_t n1 = ev.hits1.size(), n2 = ev.hits2.size();
  if (n1 + n2 < 6) return G;

  std::vector<double> X;
  X.reserve(3*(n1 + n2));
  auto push = [&](const std::vector<Hit>& hs) {
    for (const Hit& h : hs) {
      X.push_back(h.x - ev.vertex.x);
      X.push_back(h.y - ev.vertex.y);
      X.push_back(h.z - ev.vertex.z);
    }
  };
  push(ev.hits1); push(ev.hits2);
  const std::size_t N = n1 + n2;

  double C[3][3] = {};
  for (std::size_t r = 0; r < N; ++r)
    for (int i = 0; i < 3; ++i)
      for (int j = 0; j < 3; ++j) C[i][j] += X[3*r + i]*X[3*r + j];
  double V[3][3], w[3];
  eig3(C, V, w);
  const double e1[3] = {V[0][0], V[1][0], V[2][0]};
  const double e2[3] = {V[0][1], V[1][1], V[2][1]};
  for (int i = 0; i < 3; ++i) G.nplane[i] = V[i][2];

  // Drift axis. The midpoint of the pair lies on it.
  std::vector<double> ua(N), ub(N);
  for (std::size_t r = 0; r < N; ++r) {
    ua[r] = X[3*r]*e1[0] + X[3*r+1]*e1[1] + X[3*r+2]*e1[2];
    ub[r] = X[3*r]*e2[0] + X[3*r+1]*e2[1] + X[3*r+2]*e2[2];
  }
  double caa = 0.0, cab = 0.0, cbb = 0.0;
  for (std::size_t r = 0; r < N; ++r) {
    caa += ua[r]*ua[r]; cab += ua[r]*ub[r]; cbb += ub[r]*ub[r];
  }
  const double tr = caa + cbb, det = caa*cbb - cab*cab;
  const double disc = std::sqrt(std::max(tr*tr/4.0 - det, 0.0));
  const double l1 = tr/2.0 + disc;
  double d2[2];
  if (std::fabs(cab) > 1.0e-300) { d2[0] = l1 - cbb; d2[1] = cab; }
  else if (caa >= cbb)           { d2[0] = 1.0; d2[1] = 0.0; }
  else                           { d2[0] = 0.0; d2[1] = 1.0; }
  const double dn = std::hypot(d2[0], d2[1]);
  d2[0] /= dn; d2[1] /= dn;
  double mean = 0.0;
  for (std::size_t r = 0; r < N; ++r) mean += ua[r]*d2[0] + ub[r]*d2[1];
  if (mean < 0.0) { d2[0] = -d2[0]; d2[1] = -d2[1]; }
  const double t2[2] = {-d2[1], d2[0]};

  for (int i = 0; i < 3; ++i) {
    G.bhat[i] = d2[0]*e1[i] + d2[1]*e2[i];
    G.that[i] = t2[0]*e1[i] + t2[1]*e2[i];
  }
  std::vector<double> et(N);
  for (std::size_t r = 0; r < N; ++r) et[r] = std::fabs(ua[r]*t2[0] + ub[r]*t2[1]);
  G.a_perp = quantile90(et);

  // The side on which each quirk starts.
  std::size_t i0 = 0;
  double rbest = std::numeric_limits<double>::infinity();
  for (std::size_t r = 0; r < n1; ++r) {
    const double rr = std::hypot(X[3*r], X[3*r + 1]);
    if (rr < rbest) { rbest = rr; i0 = r; }
  }
  G.s1 = (ua[i0]*t2[0] + ub[i0]*t2[1] >= 0.0) ? 1.0 : -1.0;
  G.ok = true;
  return G;
}

// A trial tension and boost, plus the measured geometry, fix the momenta.
// With the oscillation direction at angle phi from the drift axis,
// tan(phi) = tan(theta*)/gamma fixes theta*, and the measured excursion then
// fixes gamma* through A sin(theta*) = A_perp and A = (gamma* - 1) m / sigma.
inline void parFromGeometry(const Geometry& G, double log10_sigma, double gb,
                            double m0, double phi_osc, double* out) {
  const double sigma = std::pow(10.0, log10_sigma);
  const double gam = std::sqrt(1.0 + gb*gb);
  const double beta_mag = gb/gam;
  const double th = std::atan2(gam*std::sin(phi_osc), std::cos(phi_osc));
  const double st = std::max(std::fabs(std::sin(th)), 0.05);
  const double A = G.a_perp/st;
  const double gstar = 1.0 + A*sigma/m0;
  const double pstar = m0*std::sqrt(std::max(gstar*gstar - 1.0, 1.0e-8));
  const double ct = std::cos(th), s_ = std::sin(th);
  double nax[3], bv[3];
  for (int i = 0; i < 3; ++i) {
    nax[i] = ct*G.bhat[i] + s_*G.that[i]*G.s1;
    bv[i] = beta_mag*G.bhat[i];
  }
  const double k = (gam - 1.0)/(beta_mag*beta_mag);
  const double estar = std::hypot(pstar, m0);
  for (int q = 0; q < 2; ++q) {
    const double s = (q == 0) ? 1.0 : -1.0;
    double pr[3], dot = 0.0;
    for (int i = 0; i < 3; ++i) { pr[i] = s*pstar*nax[i]; dot += pr[i]*bv[i]; }
    const double c = k*dot + gam*estar;
    for (int i = 0; i < 3; ++i) out[3*q + i] = (pr[i] + c*bv[i])/1000.0;
  }
  out[6] = log10_sigma;
}

}  // namespace InDet::QuirkFit
#endif
