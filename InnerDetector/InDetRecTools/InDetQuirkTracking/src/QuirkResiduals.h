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

// A module sits either on a barrel cylinder of radius rlay or on an endcap
// disc at z. The fit measures r-phi on both; the second coordinate is z on a
// cylinder and r on a disc, which is what sig_long describes.
struct Hit {
  double x, y, z;        // global position, mm
  double rlay;           // cylinder radius, mm, barrel only
  double sig_rphi, sig_long;
  bool endcap{false};
  double surf() const { return endcap ? z : rlay; }
};

// A surface the trajectory can cross: a cylinder of radius c, or a disc at
// z = c.
struct Surface {
  double c{0.0};
  bool disc{false};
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

// z and its slope at a rest frame time
inline void zAndSlope(const PairKin<double>& K, const Eigen::Vector3d& vtx,
                      double s, double t, const Phase& ph,
                      double& z, double& dz) {
  double u, ud;
  waveform(K, t, ph, u, ud);
  z = vtx.z() + K.d[2]*t + s*u*K.w[2];
  dz = K.d[2] + s*ud*K.w[2];
}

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
  std::vector<Surface> surf;                  // the surfaces, in input order
  std::vector<std::vector<double>> t;         // crossing times per surface
  std::vector<double> t_near;                 // closest approach per surface
  std::vector<double> d_near;                 // distance to the surface there
  bool ok{false};
};

inline CrossTable findCrossings(const PairKin<double>& K,
                                const Eigen::Vector3d& vtx, double s,
                                const std::vector<Surface>& surfaces,
                                const FitOpts& o) {
  using namespace detail;
  CrossTable C;
  const std::size_t ns = surfaces.size();
  C.surf = surfaces;
  C.t.assign(ns, {});
  C.t_near.assign(ns, 0.0);
  C.d_near.assign(ns, std::numeric_limits<double>::infinity());
  if (!K.ok || ns == 0) return C;

  const double tmax = timeToLeave(K, vtx, o);
  if (!(tmax > 0.0) || !std::isfinite(tmax)) return C;

  // Cylinders ordered by r^2 and discs by z, so the surfaces a step can reach
  // are a contiguous block and in the common case the block is empty.
  std::vector<std::size_t> cyl, disc;
  for (std::size_t j = 0; j < ns; ++j)
    (surfaces[j].disc ? disc : cyl).push_back(j);
  std::sort(cyl.begin(), cyl.end(), [&](std::size_t a, std::size_t b) {
    return surfaces[a].c < surfaces[b].c; });
  std::sort(disc.begin(), disc.end(), [&](std::size_t a, std::size_t b) {
    return surfaces[a].c < surfaces[b].c; });
  std::vector<double> cylR2(cyl.size()), discZ(disc.size());
  for (std::size_t k = 0; k < cyl.size(); ++k)
    cylR2[k] = surfaces[cyl[k]].c*surfaces[cyl[k]].c;
  for (std::size_t k = 0; k < disc.size(); ++k)
    discZ[k] = surfaces[disc[k]].c;

  // A single step moves the track at most h_brack. The speed includes the
  // oscillation, so that is resolved by the same bound.
  const double wT = std::hypot(K.w[0], K.w[1]);
  const double speedT = std::hypot(K.d[0], K.d[1]) + wT*(K.p0/K.E0);
  const double speedZ = std::fabs(K.d[2]) + std::fabs(K.w[2])*(K.p0/K.E0);
  const double speed = std::max(speedT, speedZ);
  double dt = (speed > 1.0e-12) ? o.h_brack/speed : tmax;
  long n = (long)std::ceil(tmax/dt);
  if (n < 8) n = 8;
  if (n > o.max_steps) n = o.max_steps;
  dt = tmax/double(n);

  // Refine one crossing of surface j, bracketed by [a, b].
  auto refine = [&](std::size_t j, double a, double b, double fa, double fb) {
    const bool d = surfaces[j].disc;
    const double T = d ? surfaces[j].c : surfaces[j].c*surfaces[j].c;
    double t = 0.5*(a + b);
    for (int it = 0; it < 40; ++it) {
      double v, dv;
      if (d) zAndSlope(K, vtx, s, t, phaseOf(t, K), v, dv);
      else   r2AndSlope(K, vtx, s, t, phaseOf(t, K), v, dv);
      const double f = v - T;
      if (f == 0.0) break;
      if (fa*f < 0.0) { b = t; fb = f; } else { a = t; fa = f; }
      double tn = (std::fabs(dv) > 1.0e-30) ? t - f/dv : 0.5*(a + b);
      if (!(tn > a && tn < b)) tn = 0.5*(a + b);
      if (std::fabs(tn - t) <= 1.0e-14*std::fabs(tn) + 1.0e-18) { t = tn; break; }
      t = tn;
    }
    return t;
  };

  double tp = 0.0;
  double r2p, dr2p, zp, dzp;
  r2AndSlope(K, vtx, s, tp, phaseOf(0.0, K), r2p, dr2p);
  zAndSlope(K, vtx, s, tp, phaseOf(0.0, K), zp, dzp);
  if (!std::isfinite(r2p) || !std::isfinite(zp)) return C;

  for (long i = 1; i <= n; ++i) {
    const double tc = double(i)*dt;
    const Phase phc = phaseOf(tc, K);
    double r2c, dr2c, zc, dzc;
    r2AndSlope(K, vtx, s, tc, phc, r2c, dr2c);
    zAndSlope(K, vtx, s, tc, phc, zc, dzc);
    if (!std::isfinite(r2c) || !std::isfinite(zc)) return C;

    // cylinders
    {
      const double lo = std::min(r2p, r2c), hi = std::max(r2p, r2c);
      const double rp = std::sqrt(std::max(r2p, 0.0));
      std::size_t k0 = std::size_t(
          std::lower_bound(cylR2.begin(), cylR2.end(), lo) - cylR2.begin());
      for (std::size_t k = k0; k < cylR2.size() && cylR2[k] <= hi; ++k) {
        const std::size_t j = cyl[k];
        const double d = std::fabs(rp - surfaces[j].c);
        if (d < C.d_near[j]) { C.d_near[j] = d; C.t_near[j] = tp; }
        if ((long)C.t[j].size() >= o.max_cross) continue;
        const double fa = r2p - cylR2[k], fb = r2c - cylR2[k];
        if (fa == 0.0) { C.t[j].push_back(tp); continue; }
        if (fa*fb > 0.0) continue;
        C.t[j].push_back(refine(j, tp, tc, fa, fb));
      }
    }
    // discs
    {
      const double lo = std::min(zp, zc), hi = std::max(zp, zc);
      std::size_t k0 = std::size_t(
          std::lower_bound(discZ.begin(), discZ.end(), lo) - discZ.begin());
      for (std::size_t k = k0; k < discZ.size() && discZ[k] <= hi; ++k) {
        const std::size_t j = disc[k];
        const double d = std::fabs(zp - surfaces[j].c);
        if (d < C.d_near[j]) { C.d_near[j] = d; C.t_near[j] = tp; }
        if ((long)C.t[j].size() >= o.max_cross) continue;
        const double fa = zp - discZ[k], fb = zc - discZ[k];
        if (fa == 0.0) { C.t[j].push_back(tp); continue; }
        if (fa*fb > 0.0) continue;
        C.t[j].push_back(refine(j, tp, tc, fa, fb));
      }
    }
    r2p = r2c; dr2p = dr2c; zp = zc; dzp = dzc;
    tp = tc;
  }

  // Surfaces the pair does not reach need a closest approach, so that the cost
  // function stays differentiable there. A coarse sweep over those is enough.
  std::vector<std::size_t> miss;
  for (std::size_t j = 0; j < ns; ++j) if (C.t[j].empty()) miss.push_back(j);
  if (!miss.empty()) {
    long nc = n/8; if (nc < 8) nc = 8;
    const double dtc = tmax/double(nc);
    for (long i = 0; i <= nc; ++i) {
      const double t = double(i)*dtc;
      const Phase ph = phaseOf(t, K);
      double r2t, dr2t, zt, dzt;
      r2AndSlope(K, vtx, s, t, ph, r2t, dr2t);
      zAndSlope(K, vtx, s, t, ph, zt, dzt);
      if (!std::isfinite(r2t) || !std::isfinite(zt)) break;
      const double rt = std::sqrt(std::max(r2t, 0.0));
      for (std::size_t j : miss) {
        const double d = surfaces[j].disc ? std::fabs(zt - surfaces[j].c)
                                          : std::fabs(rt - surfaces[j].c);
        if (d < C.d_near[j]) { C.d_near[j] = d; C.t_near[j] = t; }
      }
    }
  }
  C.ok = true;
  return C;
}

// Pick, for each hit, the crossing of its own layer that fits it best.
inline void matchHits(const PairKin<double>& K, const Eigen::Vector3d& vtx,
                      double s, const std::vector<Hit>& hits,
                      const std::vector<int>& surfIdx, const CrossTable& C,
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
    const int j = surfIdx[h];
    const double rh = std::hypot(H.x, H.y);
    const double pxh = -H.y/rh, pyh = H.x/rh;
    const double srp = H.sig_rphi*scale, slg = H.sig_long*scale;

    // Within the surface the second coordinate is z on a cylinder and r on a
    // disc.
    auto residual = [&](double cx, double cy, double cz,
                        double& drp, double& dlg) {
      drp = ((cx - H.x)*pxh + (cy - H.y)*pyh)/srp;
      dlg = H.endcap ? (std::hypot(cx, cy) - rh)/slg
                     : (cz - H.z)/slg;
    };

    double best = std::numeric_limits<double>::infinity();
    double brp = 0.0, blg = 0.0;
    Match M;
    for (double t : C.t[j]) {
      const Phase ph = phaseOf(t, K);
      double cx, cy, cz;
      posAt(K, vtx, s, t, ph, cx, cy, cz);
      double drp, dlg;
      residual(cx, cy, cz, drp, dlg);
      const double d = drp*drp + dlg*dlg;
      if (d < best) {
        best = d; brp = drp; blg = dlg;
        M.t = t; M.ph = ph; M.crossed = true; M.valid = true;
      }
    }
    if (M.valid) {
      res[off + 2*(int)h]     = brp;
      res[off + 2*(int)h + 1] = blg;
    } else if (std::isfinite(C.d_near[j])) {
      const double t = C.t_near[j];
      const Phase ph = phaseOf(t, K);
      double cx, cy, cz;
      posAt(K, vtx, s, t, ph, cx, cy, cz);
      double fr, flg;
      residual(cx, cy, cz, fr, flg);
      // the surface is not reached: the shortfall is added to the residual
      const double fd = C.d_near[j]/scale;
      res[off + 2*(int)h]     = std::copysign(std::sqrt(fr*fr + fd*fd), fr);
      res[off + 2*(int)h + 1] = flg;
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
