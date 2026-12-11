/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
// Layer crossings and the residual vector, with an exact Jacobian.
//
// Crossings are bracketed on a coarse sweep of r^2(t) and located by Newton's
// method. The Jacobian reuses them: where r^2(t*) = R^2 the implicit function
// theorem gives dt*/dpar, which one Newton step in dual arithmetic
// reproduces.
#ifndef INDETQUIRKTRACKING_QUIRKRESIDUALS_H
#define INDETQUIRKTRACKING_QUIRKRESIDUALS_H

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>
#include "QuirkPath.h"

namespace InDet::QuirkFit {

struct Hit {
  double x, y, z;        // global position, mm
  double rlay;           // nominal radius of the module, mm
  double sig_rphi, sig_z;
};

struct FitOpts {
  double h_brack = 1.5;      // bracketing resolution along the path, mm
  double r_reach = 1150.0;   // stop once the pair is outside this radius
  double z_reach = 2250.0;   // or outside this |z|
  double n_period_max = 60.0;
  int max_steps = 400000;
  int max_cross = 256;
  double bz = 0.0;           // solenoid, T (0 selects the closed form)
  double dt_field = 0.10;    // RK4 step for the field case, mm of flight
  int n_per_osc = 40;
};

// Residual used when the trajectory does not reach a hit. Kept finite because
// it enters the chi2, where an infinity would make the whole fit unusable.
constexpr double BIGRES = 1.0e6;

// One matched crossing, or a closest approach if the layer is never reached.
struct Match {
  double t{0.0};
  Phase ph{};
  bool crossed{false};
  bool valid{false};
};

namespace detail {

// transverse radius squared at a rest frame time
inline void r2AndSlope(const PairKin<double>& K, const Eigen::Vector3d& vtx, double s,
                       double t, const Phase& ph, double& r2, double& dr2) {
  double u, ud;
  waveform(K, t, ph, u, ud);
  const double qx = vtx.x() + K.d[0]*t + s*u*K.w[0];
  const double qy = vtx.y() + K.d[1]*t + s*u*K.w[1];
  const double vx = K.d[0] + s*ud*K.w[0];
  const double vy = K.d[1] + s*ud*K.w[1];
  r2 = qx*qx + qy*qy;
  dr2 = 2.0*(qx*vx + qy*vy);
}

template <class T>
inline void posAt(const PairKin<T>& K, const Eigen::Vector3d& vtx, double s, const T& t,
                  const Phase& ph, T& x, T& y, T& z) {
  T u, ud;
  waveform(K, t, ph, u, ud);
  const T su = T(s)*u;
  x = T(vtx.x()) + K.d[0]*t + su*K.w[0];
  y = T(vtx.y()) + K.d[1]*t + su*K.w[1];
  z = T(vtx.z()) + K.d[2]*t + su*K.w[2];
}

// The rest frame time after which the quirk is certainly outside the tracker.
// Exact, since the drift is monotonic and the oscillation is bounded.
inline double timeToLeave(const PairKin<double>& K, const Eigen::Vector3d& vtx,
                          const FitOpts& o) {
  const double dT = std::hypot(K.d[0], K.d[1]);
  const double wT = std::hypot(K.w[0], K.w[1]);
  const double vT = std::hypot(vtx.x(), vtx.y());
  double tr = std::numeric_limits<double>::infinity();
  if (dT > 1.0e-12) tr = (o.r_reach + vT + K.amp*wT)/dT;
  double tz = std::numeric_limits<double>::infinity();
  if (std::fabs(K.d[2]) > 1.0e-12)
    tz = (o.z_reach + std::fabs(vtx.z()) + K.amp*std::fabs(K.w[2]))/std::fabs(K.d[2]);
  double t = std::min(tr, tz);
  const double cap = o.n_period_max*K.tau;
  if (!std::isfinite(t) || t > cap) t = cap;
  return t;
}

}  // namespace detail

// Crossing times of one quirk with each distinct layer radius.
struct CrossTable {
  std::vector<double> r2;                     // squared layer radii, sorted
  std::vector<std::vector<double>> t;         // crossing times per radius
  std::vector<double> t_near;                 // closest approach per radius
  std::vector<double> d_near;                 // |r - R| there
  bool ok{false};
};

inline CrossTable findCrossings(const PairKin<double>& K, const Eigen::Vector3d& vtx,
                                double s, const std::vector<double>& radii,
                                const FitOpts& o) {
  using namespace detail;
  CrossTable C;
  const std::size_t nr = radii.size();
  C.r2.resize(nr);
  for (std::size_t j = 0; j < nr; ++j) C.r2[j] = radii[j]*radii[j];
  C.t.assign(nr, {});
  C.t_near.assign(nr, 0.0);
  C.d_near.assign(nr, std::numeric_limits<double>::infinity());
  if (!K.ok || nr == 0) return C;

  const double tmax = timeToLeave(K, vtx, o);
  if (!(tmax > 0.0) || !std::isfinite(tmax)) return C;

  // A single step moves the track at most h_brack in the transverse plane.
  // The speed includes the oscillation, so that is resolved by the same
  // bound.
  const double wT = std::hypot(K.w[0], K.w[1]);
  const double speed = std::hypot(K.d[0], K.d[1]) + wT*(K.p0/K.E0);
  double dt = (speed > 1.0e-12) ? o.h_brack/speed : tmax;
  long n = (long)std::ceil(tmax/dt);
  if (n < 8) n = 8;
  if (n > o.max_steps) n = o.max_steps;
  dt = tmax/double(n);

  double tp = 0.0;
  double r2p, dr2p;
  r2AndSlope(K, vtx, s, tp, phaseOf(0.0, K), r2p, dr2p);
  if (!std::isfinite(r2p)) return C;

  for (long i = 1; i <= n; ++i) {
    const double tc = double(i)*dt;
    const Phase phc = phaseOf(tc, K);
    double r2c, dr2c;
    r2AndSlope(K, vtx, s, tc, phc, r2c, dr2c);
    if (!std::isfinite(r2c)) return C;

    const double lo = (r2p < r2c) ? r2p : r2c;
    const double hi = (r2p < r2c) ? r2c : r2p;
    std::size_t j0 = std::size_t(std::lower_bound(C.r2.begin(), C.r2.end(), lo)
                                 - C.r2.begin());
    for (std::size_t j = j0; j < nr && C.r2[j] <= hi; ++j) {
      if ((long)C.t[j].size() >= o.max_cross) continue;
      const double R2 = C.r2[j];
      double a = tp, b = tc, fa = r2p - R2, fb = r2c - R2;
      if (fa == 0.0) { C.t[j].push_back(a); continue; }
      if (fa*fb > 0.0) continue;
      double t = 0.5*(a + b);
      for (int it = 0; it < 40; ++it) {
        double r2t, dr2t;
        r2AndSlope(K, vtx, s, t, phaseOf(t, K), r2t, dr2t);
        const double f = r2t - R2;
        if (f == 0.0) break;
        if (fa*f < 0.0) { b = t; fb = f; } else { a = t; fa = f; }
        double tn = (std::fabs(dr2t) > 1.0e-30) ? t - f/dr2t : 0.5*(a + b);
        if (!(tn > a && tn < b)) tn = 0.5*(a + b);
        if (std::fabs(tn - t) <= 1.0e-14*std::fabs(tn) + 1.0e-18) { t = tn; break; }
        t = tn;
      }
      C.t[j].push_back(t);
    }
    tp = tc; r2p = r2c;
  }

  // Layers the pair does not reach need a closest approach, so that the cost
  // function stays differentiable there.
  std::vector<std::size_t> miss;
  for (std::size_t j = 0; j < nr; ++j) if (C.t[j].empty()) miss.push_back(j);
  if (!miss.empty()) {
    long nc = n/8; if (nc < 8) nc = 8;
    const double dtc = tmax/double(nc);
    for (long i = 0; i <= nc; ++i) {
      const double t = double(i)*dtc;
      double r2t, dr2t;
      r2AndSlope(K, vtx, s, t, phaseOf(t, K), r2t, dr2t);
      if (!std::isfinite(r2t)) break;
      const double rt = std::sqrt(r2t);
      for (std::size_t j : miss) {
        const double d = std::fabs(rt - radii[j]);
        if (d < C.d_near[j]) { C.d_near[j] = d; C.t_near[j] = t; }
      }
    }
  }
  C.ok = true;
  return C;
}

// Pick, for each hit, the crossing of its own layer that fits it best.
inline void matchHits(const PairKin<double>& K, const Eigen::Vector3d& vtx, double s,
                      const std::vector<Hit>& hits,
                      const std::vector<int>& radIdx, const CrossTable& C,
                      double scale, std::vector<Match>& out,
                      double* res, int off) {
  using namespace detail;
  const std::size_t nh = hits.size();
  out.assign(nh, Match{});
  if (!C.ok) {
    for (std::size_t h = 0; h < 2*nh; ++h) res[off + (int)h] = BIGRES;
    return;
  }
  for (std::size_t h = 0; h < nh; ++h) {
    const Hit& H = hits[h];
    const int j = radIdx[h];
    const double rh = std::hypot(H.x, H.y);
    const double pxh = -H.y/rh, pyh = H.x/rh;
    const double srp = H.sig_rphi*scale, sz = H.sig_z*scale;

    double best = std::numeric_limits<double>::infinity();
    double brp = 0.0, bz = 0.0;
    Match M;
    for (double t : C.t[j]) {
      const Phase ph = phaseOf(t, K);
      double cx, cy, cz;
      posAt(K, vtx, s, t, ph, cx, cy, cz);
      const double drp = ((cx - H.x)*pxh + (cy - H.y)*pyh)/srp;
      const double dz = (cz - H.z)/sz;
      const double d = drp*drp + dz*dz;
      if (d < best) {
        best = d; brp = drp; bz = dz;
        M.t = t; M.ph = ph; M.crossed = true; M.valid = true;
      }
    }
    if (M.valid) {
      res[off + 2*(int)h]     = brp;
      res[off + 2*(int)h + 1] = bz;
    } else if (std::isfinite(C.d_near[j])) {
      const double t = C.t_near[j];
      const Phase ph = phaseOf(t, K);
      double cx, cy, cz;
      posAt(K, vtx, s, t, ph, cx, cy, cz);
      const double fr = ((cx - H.x)*pxh + (cy - H.y)*pyh)/srp;
      const double fz = (cz - H.z)/sz;
      const double fd = C.d_near[j]/scale;
      res[off + 2*(int)h]     = std::copysign(std::sqrt(fr*fr + fd*fd), fr);
      res[off + 2*(int)h + 1] = fz;
      M.t = t; M.ph = ph; M.crossed = false; M.valid = true;
    } else {
      res[off + 2*(int)h]     = BIGRES;
      res[off + 2*(int)h + 1] = BIGRES;
    }
    out[h] = M;
  }
}

}  // namespace InDet::QuirkFit
#endif
