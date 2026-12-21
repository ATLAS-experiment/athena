/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
// The residual vector and its exact Jacobian for one event.
//
// Each hit is a point with resolutions along r-phi, along the long coordinate
// (z on a barrel cylinder, r on an endcap disc) and along the sensor normal.
// It is compared with the closest approach of its quirk's path in that metric,
// so a poorly measured direction costs little and does not leak into the well
// measured one. The path is sampled at a fixed spacing in the lab, the nearest
// sample is refined by golden section search and then by Newton's method on
// (pos - hit)^T W v = 0. Since that vanishes at the closest approach, the
// implicit function theorem gives dt*/dpar, which one Newton step in dual
// arithmetic reproduces.
#ifndef INDETQUIRKTRACKING_QUIRKRESIDUALS_H
#define INDETQUIRKTRACKING_QUIRKRESIDUALS_H
#include "QuirkPath.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <utility>
#include <vector>


namespace InDet::QuirkFit {

struct Hit {
  Eigen::Vector3d pos;          // global position, mm
  double sig_rphi{}, sig_long{};    // mm; long is z on a cylinder, r on a disc
  bool endcap{false};
};

// r-phi, long coordinate and normal
constexpr int RES_PER_HIT = 3;

struct Event {
  std::vector<Hit> hits1, hits2;
  Eigen::Vector3d vertex{Eigen::Vector3d::Zero()};
  int nres() const { return RES_PER_HIT*int(hits1.size() + hits2.size()); }
};

struct FitOpts {
  double step = 2.0;          // sampling step along the path, mm
  double r_reach = 1150.0;    // sample until the pair is outside this radius
  double z_reach = 3000.0;    // or this |z|; the SCT endcap reaches 2.7 m
  double n_period_max = 60.0;
  long max_steps = 400000;
  double sig_normal = 1.0;    // resolution along the sensor normal, mm
};

// Rows: the r-phi, long and normal directions at a hit, each over its
// resolution. B*(pos - hit) is the residual vector and B^T B the metric.
inline Eigen::Matrix3d sensorFrame(const Hit& H, double sig_normal) {
  const double rh = std::hypot(H.pos.x(), H.pos.y());
  const Eigen::Vector3d ephi(-H.pos.y()/rh, H.pos.x()/rh, 0.0);
  const Eigen::Vector3d erad(H.pos.x()/rh, H.pos.y()/rh, 0.0);
  Eigen::Matrix3d B;
  B.row(0) = ephi/H.sig_rphi;
  B.row(1) = (H.endcap ? erad : Eigen::Vector3d::UnitZ())/H.sig_long;
  B.row(2) = (H.endcap ? Eigen::Vector3d::UnitZ() : erad)/sig_normal;
  return B;
}

// Residual of a hit on a trajectory that cannot be built. Finite, because it
// enters the chi2.
constexpr double BIGRES = 1.0e6;

namespace detail {

// g(t) = (pos - hit)^T W v, which vanishes at the closest approach, and dg/dt.
inline std::pair<double, double> stationarity(const PairKin<double>& K,
                                              const Eigen::Vector3d& vtx, double s,
                                              double t, const Phase& ph,
                                              const Eigen::Vector3d& hit,
                                              const Eigen::Matrix3d& W) {
  const Eigen::Vector3d dp = posAt(K, vtx, s, t, ph) - hit;
  const Eigen::Vector3d v = velAt(K, s, t, ph);
  const Eigen::Vector3d acc = K.w*(s*waveformAccel(K, t, ph));
  return {dp.dot(W*v), v.dot(W*v) + dp.dot(W*acc)};
}

// Rest frame time of the closest approach of quirk s to each hit, in the
// metric of each hit. False if the path cannot be sampled.
inline bool closestApproach(const PairKin<double>& K, const Eigen::Vector3d& vtx,
                            double s, const std::vector<Hit>& hits,
                            const FitOpts& o, std::vector<double>& tbest) {
  const std::size_t n = hits.size();
  tbest.assign(n, 0.0);
  const double tmax = timeToLeave(K, vtx, o.r_reach, o.z_reach, o.n_period_max);
  const double speed = K.d.norm() + K.w.norm();   // bounds |dpos/dt|
  if (!(speed > 0.0) || !(tmax > 0.0) || !std::isfinite(tmax)) return false;
  // Compared with the cap before multiplying: on a wild trial point the step
  // count overflows a long, or a double.
  const long nstep = (tmax >= o.step*double(o.max_steps)/speed)
      ? o.max_steps : std::max(1L, long(std::ceil(tmax*speed/o.step)));
  const double dt = tmax/double(nstep);
  auto pos = [&](double t) { return posAt(K, vtx, s, t, phaseOf(t, K)); };

  std::vector<Eigen::Matrix3d> W(n);
  for (std::size_t h = 0; h < n; ++h) {
    const Eigen::Matrix3d B = sensorFrame(hits[h], o.sig_normal);
    W[h] = B.transpose()*B;
  }
  auto dist = [&](std::size_t h, const Eigen::Vector3d& p) {
    const Eigen::Vector3d d = p - hits[h].pos;
    return d.dot(W[h]*d);
  };

  std::vector<double> best(n, std::numeric_limits<double>::infinity());
  std::vector<long> ib(n, 0);
  for (long i = 0; i <= nstep; ++i) {
    const Eigen::Vector3d p = pos(double(i)*dt);
    for (std::size_t h = 0; h < n; ++h) {
      const double d2 = dist(h, p);
      if (d2 < best[h]) { best[h] = d2; ib[h] = i; }
    }
  }

  constexpr double GR = 0.6180339887498949;
  for (std::size_t h = 0; h < n; ++h) {
    const double lo = double(std::max(ib[h] - 1, 0L))*dt;
    const double hi = double(std::min(ib[h] + 1, nstep))*dt;
    // golden section on the steps either side of the nearest sample
    auto f = [&](double t) { return dist(h, pos(t)); };
    double a = lo, b = hi;
    double c = b - GR*(b - a), d = a + GR*(b - a);
    double fc = f(c), fd = f(d);
    for (int it = 0; it < 40; ++it) {
      if (fc < fd) { b = d; d = c; fd = fc; c = b - GR*(b - a); fc = f(c); }
      else         { a = c; c = d; fc = fd; d = a + GR*(b - a); fd = f(d); }
    }
    // Newton on g(t) = (pos - hit)^T W v, which the search finds to sqrt(eps)
    double t = 0.5*(a + b);
    for (int it = 0; it < 3; ++it) {
      const auto [g, gp] = stationarity(K, vtx, s, t, phaseOf(t, K), hits[h].pos, W[h]);
      if (!(gp > 0.0)) break;
      const double tn = t - g/gp;
      if (!(tn >= lo && tn <= hi)) break;
      t = tn;
    }
    tbest[h] = t;
  }
  return true;
}

// The residuals of one hit at rest frame time t, and their gradient,
// RES_PER_HIT rows of NP, if KD is given.
inline void hitResidual(const PairKin<double>& K, const PairKin<Dual>* KD,
                        const Eigen::Vector3d& vtx, double s, const Hit& H,
                        double t, double scale, double sig_normal, double* r,
                        double* jac) {
  const Eigen::Matrix3d B = sensorFrame(H, sig_normal)/scale;
  const Phase ph = phaseOf(t, K);
  const Eigen::Vector3d dp = posAt(K, vtx, s, t, ph) - H.pos;
  Eigen::Vector3d::Map(r) = B*dp;
  if (!KD) return;

  // one Newton step on g = (pos - hit)^T W v in dual arithmetic: t keeps its
  // value and gains the derivatives dt*/dpar
  const Eigen::Matrix3d W = B.transpose()*B;
  const Vec3<Dual> hd = H.pos.cast<Dual>();
  Dual td(t);
  const Dual g = (W.cast<Dual>()*(posAt(*KD, vtx, s, td, ph) - hd)).dot(velAt(*KD, s, td, ph));
  const double gp = stationarity(K, vtx, s, t, ph, H.pos, W).second;
  if (std::fabs(gp) > 1.0e-30) {
    td = td - g/Dual(gp);
    td.v = t;
  }
  const Vec3<Dual> rd = B.cast<Dual>()*(posAt(*KD, vtx, s, td, ph) - hd);
  for (int j = 0; j < RES_PER_HIT; ++j) std::copy(rd[j].d, rd[j].d + NP, jac + j*NP);
}

}  // namespace detail

// Residual vector, and if jac is not null its Jacobian, nres x NP row major.
// False if the parameters give no usable trajectory.
inline bool evaluate(const Par& par, const Event& ev, double m0, double scale,
                     const FitOpts& o, double* res, double* jac) {
  using namespace detail;
  const int nr = ev.nres();
  if (jac) std::fill(jac, jac + nr*NP, 0.0);
  const PairKin<double> K = buildKin<double>(par.data(), m0);
  std::vector<double> t1, t2;
  if (!K.ok || !closestApproach(K, ev.vertex, +1.0, ev.hits1, o, t1) ||
      !closestApproach(K, ev.vertex, -1.0, ev.hits2, o, t2)) {
    std::fill(res, res + nr, BIGRES);
    return false;
  }

  PairKin<Dual> KD;
  if (jac) {
    Dual pd[NP];
    for (int i = 0; i < NP; ++i) pd[i] = Dual::var(par[i], i);
    KD = buildKin<Dual>(pd, m0);
  }
  const PairKin<Dual>* kd = (jac && KD.ok) ? &KD : nullptr;
  int row = 0;
  for (int q = 0; q < 2; ++q) {
    const std::vector<Hit>& hs = q ? ev.hits2 : ev.hits1;
    const std::vector<double>& ts = q ? t2 : t1;
    for (std::size_t h = 0; h < hs.size(); ++h, row += RES_PER_HIT)
      hitResidual(K, kd, ev.vertex, q ? -1.0 : 1.0, hs[h], ts[h], scale, o.sig_normal,
                  &res[row], jac ? &jac[row*NP] : nullptr);
  }
  for (int k = 0; k < nr; ++k)
    if (!std::isfinite(res[k])) res[k] = BIGRES;
  if (jac)
    for (int k = 0; k < nr*NP; ++k)
      if (!std::isfinite(jac[k])) jac[k] = 0.0;
  return true;
}

// Mean 3D distance of each quirk's hits to its path, mm. With unit resolutions
// the metric is Euclidean. Negative if there is no usable trajectory.
inline std::array<double, 2> meanDistance(const Par& par, const Event& event,
                                          double m0, FitOpts o) {
  Event ev = event;
  for (auto* hits : {&ev.hits1, &ev.hits2})
    for (Hit& h : *hits) h.sig_rphi = h.sig_long = 1.0;
  o.sig_normal = 1.0;
  Eigen::Matrix<double, RES_PER_HIT, Eigen::Dynamic> res(RES_PER_HIT, ev.nres()/RES_PER_HIT);
  if (!evaluate(par, ev, m0, 1.0, o, res.data(), nullptr)) return {-1.0, -1.0};
  const Eigen::RowVectorXd d = res.colwise().norm();
  return {d.head(ev.hits1.size()).mean(), d.tail(ev.hits2.size()).mean()};
}

}  // namespace InDet::QuirkFit
#endif
