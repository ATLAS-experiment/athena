/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
// Trajectory of the pair in a constant axial field. No closed form exists, so
// the pair is integrated. The mass is an independent parameter here, since the
// Lorentz force does not follow the scaling of (m, p, sigma).
#ifndef INDETQUIRKTRACKING_QUIRKFIELDPATH_H
#define INDETQUIRKTRACKING_QUIRKFIELDPATH_H

#include <vector>
#include "QuirkResiduals.h"

namespace InDet::QuirkFit {

constexpr double KAPPA = 0.299792458;      // MeV / (mm T)
constexpr double HBARC_MEV_MM = 1.9732705e-10;

template <class T>
struct State {
  Eigen::Matrix<T, 3, 1> x{Eigen::Matrix<T, 3, 1>::Zero()};
  Eigen::Matrix<T, 3, 1> p{Eigen::Matrix<T, 3, 1>::Zero()};
};

template <class T>
inline Eigen::Matrix<T, 3, 1> stringForce(const Eigen::Matrix<T, 3, 1>& v, const Eigen::Matrix<T, 3, 1>& uh, const T& sigma) {
  using std::sqrt;
  const T vpar = v.dot(uh);
  const Eigen::Matrix<T, 3, 1> vp = v - vpar*uh;
  T arg = T(1.0) - vp.squaredNorm();
  if (value(arg) < 1.0e-12) arg = T(1.0e-12);
  const T g = sqrt(arg);
  return sigma*(g*uh + (vpar/g)*vp);
}

// The string axis is carried as state rather than recomputed from r2 - r1.
// The quirks cross twice per oscillation, where the separation vanishes and
// the derivative of (r2 - r1)/|r2 - r1| diverges. The direction is constant
// between crossings, so carrying it is exact.
template <class T>
inline void deriv(const State<T>& a, const State<T>& b, const T& m,
                  const T& sigma, const Eigen::Matrix<T, 3, 1>& ax, double dmin, double bz,
                  double q1, double q2, State<T>& da, State<T>& db) {
  using std::sqrt;
  const Eigen::Matrix<T, 3, 1> v1 = a.p/sqrt(a.p.squaredNorm() + m*m);
  const Eigen::Matrix<T, 3, 1> v2 = b.p/sqrt(b.p.squaredNorm() + m*m);

  const Eigen::Matrix<T, 3, 1> d = b.x - a.x;
  const T dn2 = d.squaredNorm();
  const Eigen::Matrix<T, 3, 1> uh = (value(dn2) > dmin*dmin) ? Eigen::Matrix<T, 3, 1>(d/sqrt(dn2)) : ax;

  // q v x B with B along z
  const Eigen::Matrix<T, 3, 1> B(T(0.0), T(0.0), T(bz));
  da.x = v1;
  db.x = v2;
  da.p = stringForce(v1, uh, sigma) + T(q1*KAPPA)*v1.cross(B);
  db.p = stringForce(v2, Eigen::Matrix<T, 3, 1>(-uh), sigma) + T(q2*KAPPA)*v2.cross(B);
}

template <class T>
inline void rk4Raw(State<T>& a, State<T>& b, const T& m, const T& sigma,
                   const Eigen::Matrix<T, 3, 1>& ax, double dmin, double bz, double q1,
                   double q2, const T& h) {
  State<T> k1a, k1b, k2a, k2b, k3a, k3b, k4a, k4b, ta, tb;
  const auto advance = [](const State<T>& s0, const State<T>& k, const T& step,
                          State<T>& out) {
    out.x = s0.x + step*k.x;
    out.p = s0.p + step*k.p;
  };
  const T h2 = h*T(0.5);
  deriv(a, b, m, sigma, ax, dmin, bz, q1, q2, k1a, k1b);
  advance(a, k1a, h2, ta); advance(b, k1b, h2, tb);
  deriv(ta, tb, m, sigma, ax, dmin, bz, q1, q2, k2a, k2b);
  advance(a, k2a, h2, ta); advance(b, k2b, h2, tb);
  deriv(ta, tb, m, sigma, ax, dmin, bz, q1, q2, k3a, k3b);
  advance(a, k3a, h, ta);  advance(b, k3b, h, tb);
  deriv(ta, tb, m, sigma, ax, dmin, bz, q1, q2, k4a, k4b);

  const T c = h/T(6.0);
  a.x += c*(k1a.x + T(2.0)*k2a.x + T(2.0)*k3a.x + k4a.x);
  a.p += c*(k1a.p + T(2.0)*k2a.p + T(2.0)*k3a.p + k4a.p);
  b.x += c*(k1b.x + T(2.0)*k2b.x + T(2.0)*k3b.x + k4b.x);
  b.p += c*(k1b.p + T(2.0)*k2b.p + T(2.0)*k3b.p + k4b.p);
}

// A step containing a reversal of the string is only first order accurate.
// Terminating the step at the reversal and restarting there restores fourth
// order.
template <class T>
inline void rk4Step(State<T>& a, State<T>& b, const T& m, const T& sigma,
                    Eigen::Matrix<T, 3, 1>& axis, double bz, double q1, double q2, const T& h,
                    double dmin) {
  using std::sqrt;
  const State<T> a0 = a, b0 = b;
  rk4Raw(a, b, m, sigma, axis, dmin, bz, q1, q2, h);

  const T sep = (b.x - a.x).dot(axis);
  if (value(sep) >= 0.0) {
    const Eigen::Matrix<T, 3, 1> d = b.x - a.x;
    const T dn2 = d.squaredNorm();
    if (value(dn2) > dmin*dmin) {
      const T sg = (value(sep) >= 0.0) ? T(1.0) : T(-1.0);
      axis = sg*d/sqrt(dn2);
    }
    return;
  }

  const T s0 = (b0.x - a0.x).dot(axis);
  double lo = 0.0, hi = 1.0;
  double th = (value(s0) > 0.0 && value(s0) > value(sep))
              ? value(s0)/(value(s0) - value(sep)) : 0.5;
  for (int it = 0; it < 40; ++it) {
    State<T> ta = a0, tb = b0;
    rk4Raw(ta, tb, m, sigma, axis, dmin, bz, q1, q2, h*T(th));
    const T sx = (tb.x - ta.x).dot(axis);
    if (value(sx) > 0.0) lo = th; else hi = th;
    if (hi - lo < 1.0e-13) break;
    th = 0.5*(lo + hi);
  }
  State<T> ta = a0, tb = b0;
  rk4Raw(ta, tb, m, sigma, axis, dmin, bz, q1, q2, h*T(lo));
  const T e1 = sqrt(ta.p.squaredNorm() + m*m);
  const T e2 = sqrt(tb.p.squaredNorm() + m*m);
  const T sx = (tb.x - ta.x).dot(axis);
  const T vx = (tb.p/e2 - ta.p/e1).dot(axis);
  T frac(lo);
  if (std::fabs(value(vx)*value(h)) > 1.0e-30) frac = frac - sx/(vx*h);

  a = a0; b = b0;
  rk4Raw(a, b, m, sigma, axis, dmin, bz, q1, q2, h*frac);
  for (int i = 0; i < 3; ++i) axis[i] = -axis[i];      // the string reverses
  rk4Raw(a, b, m, sigma, axis, dmin, bz, q1, q2, h*(T(1.0) - frac));
}


// Cubic Hermite in the step, solved for r^2 = R^2. Fourth order accurate, so
// the crossing is located to better than the integration step.
template <class T>
inline void hermite(const Eigen::Matrix<T, 3, 1>& x0, const Eigen::Matrix<T, 3, 1>& v0, const Eigen::Matrix<T, 3, 1>& x1,
                    const Eigen::Matrix<T, 3, 1>& v1, double h, const T& s,
                    Eigen::Matrix<T, 3, 1>& out, Eigen::Matrix<T, 3, 1>& dout) {
  const T s2 = s*s, s3 = s2*s;
  const T h00 = T(2.0)*s3 - T(3.0)*s2 + T(1.0);
  const T h10 = s3 - T(2.0)*s2 + s;
  const T h01 = T(-2.0)*s3 + T(3.0)*s2;
  const T h11 = s3 - s2;
  const T g00 = T(6.0)*s2 - T(6.0)*s;
  const T g10 = T(3.0)*s2 - T(4.0)*s + T(1.0);
  const T g01 = T(-6.0)*s2 + T(6.0)*s;
  const T g11 = T(3.0)*s2 - T(2.0)*s;
  out  = h00*x0 + (T(h)*h10)*v0 + h01*x1 + (T(h)*h11)*v1;
  dout = g00*x0 + (T(h)*g10)*v0 + g01*x1 + (T(h)*g11)*v1;
}


// Integrate the pair through the field, keeping only the layer crossings.
template <class T>
inline bool fieldPass(const T* par, int np, double massFixed,
                      const std::vector<Hit>& h1, const std::vector<Hit>& h2,
                      const std::vector<int>& i1, const std::vector<int>& i2,
                      const std::vector<Surface>& surfaces,
                      const Eigen::Vector3d& vtx,
                      double scale, const FitOpts& o, T* res) {
  using std::sqrt;
  const std::size_t nr = surfaces.size();
  const int n1 = int(h1.size()), n2 = int(h2.size());
  for (int k = 0; k < 2*(n1 + n2); ++k) res[k] = T(BIGRES);

  T sigma = pow10(par[6]);
  T m = (np > 7) ? pow10(par[7]) : T(massFixed);
  if (!(value(sigma) > 0.0) || !(value(m) > 0.0)) return false;

  State<T> S[2];
  for (int q = 0; q < 2; ++q) {
    S[q].x << T(vtx.x()), T(vtx.y()), T(vtx.z());
    S[q].p << par[3*q]*T(1000.0), par[3*q + 1]*T(1000.0),
              par[3*q + 2]*T(1000.0);
  }

  double pm[2] = {0.0, 0.0}, en[2];
  for (int q = 0; q < 2; ++q) {
    Eigen::Vector3d pv;
    for (int i = 0; i < 3; ++i) pv[i] = value(S[q].p[i]);
    pm[q] = pv.norm();
    en[q] = std::hypot(pm[q], value(m));
  }
  const double esum = en[0] + en[1];
  Eigen::Vector3d bvec;
  for (int i = 0; i < 3; ++i)
    bvec[i] = (value(S[0].p[i]) + value(S[1].p[i]))/esum;
  const double bb = bvec.squaredNorm();
  const double bmag = bvec.norm();
  if (!(bmag > 1.0e-9) || bmag >= 1.0) return false;
  const double gam = 1.0/std::sqrt(1.0 - bb);
  const double p0 = pm[0]*std::sqrt(std::max(1.0 - bb, 1.0e-12));
  const double tau_lab = gam*4.0*std::max(p0, 1.0)/value(sigma);
  double h = std::min(o.dt_field, tau_lab/o.n_per_osc);
  if (!(h > 0.0) || !std::isfinite(h)) return false;

  // At the vertex the quirks coincide, so the axis starts along the relative
  // momentum.
  Eigen::Matrix<T, 3, 1> axis;
  {
    using std::sqrt;
    const Eigen::Matrix<T, 3, 1> u = S[1].p - S[0].p;
    const T un2 = u.squaredNorm();
    if (!(value(un2) > 0.0)) return false;
    axis = u/sqrt(un2);
  }
  // Window around a crossing, as a fraction of the oscillation amplitude.
  const double amp = (value(m) > 0.0)
      ? 2.0*(std::hypot(p0, value(m)) - value(m))/value(sigma) : 0.0;
  const double dmin = std::max(1.0e-4*amp, 1.0e-12);

  std::vector<std::vector<T>> cx[2], cy[2], cz[2];
  for (int q = 0; q < 2; ++q) {
    cx[q].assign(nr, {}); cy[q].assign(nr, {}); cz[q].assign(nr, {});
  }
  std::vector<double> dnear[2], tx[2], ty[2], tz[2];
  std::vector<T> nx[2], ny[2], nz[2];
  for (int q = 0; q < 2; ++q) {
    dnear[q].assign(nr, std::numeric_limits<double>::infinity());
    nx[q].assign(nr, T(0.0)); ny[q].assign(nr, T(0.0)); nz[q].assign(nr, T(0.0));
  }

  Eigen::Matrix<T, 3, 1> x0[2], v0[2], v1[2];
  auto vel = [&](const State<T>& st, Eigen::Matrix<T, 3, 1>& out) {
    out = st.p/sqrt(st.p.squaredNorm() + m*m);
  };

  const int nstep = o.max_steps;
  bool out_prev = false;
  for (int step = 0; step < nstep; ++step) {
    for (int q = 0; q < 2; ++q) {
      for (int i = 0; i < 3; ++i) x0[q][i] = S[q].x[i];
      vel(S[q], v0[q]);
    }
    rk4Step(S[0], S[1], m, sigma, axis, o.bz, 1.0, -1.0, T(h), dmin);
    for (int q = 0; q < 2; ++q) vel(S[q], v1[q]);
    if (!std::isfinite(value(S[0].x[0])) || !std::isfinite(value(S[1].x[0])))
      return false;

    bool all_out = true;
    for (int q = 0; q < 2; ++q) {
      const double ax = value(x0[q][0]), ay = value(x0[q][1]);
      const double bx = value(S[q].x[0]), by = value(S[q].x[1]);
      const double ra = std::hypot(ax, ay), rb = std::hypot(bx, by);
      if (rb < o.r_reach && std::fabs(value(S[q].x[2])) < o.z_reach)
        all_out = false;
      const double az = value(x0[q][2]), bzc = value(S[q].x[2]);
      for (std::size_t j = 0; j < nr; ++j) {
        const Surface& sf = surfaces[j];
        // A cylinder is crossed in r, a disc in z.
        const double va = sf.disc ? az : ra;
        const double vb = sf.disc ? bzc : rb;
        const double da = std::fabs(va - sf.c);
        if (da < dnear[q][j]) {
          dnear[q][j] = da;
          nx[q][j] = x0[q][0]; ny[q][j] = x0[q][1]; nz[q][j] = x0[q][2];
        }
        const double lo = std::min(va, vb), hi = std::max(va, vb);
        if (sf.c < lo || sf.c > hi) continue;
        if ((int)cx[q][j].size() >= o.max_cross) continue;
        double sl = 0.0, sh = 1.0, sm = 0.5;
        for (int it = 0; it < 50; ++it) {
          Eigen::Matrix<T, 3, 1> pp, dd;
          hermite(x0[q], v0[q], S[q].x, v1[q], h, T(sm), pp, dd);
          double f, df;
          if (sf.disc) {
            f = value(pp[2]) - sf.c;
            df = value(dd[2]);
          } else {
            f = value(pp[0])*value(pp[0]) + value(pp[1])*value(pp[1])
                - sf.c*sf.c;
            df = 2.0*(value(pp[0])*value(dd[0]) + value(pp[1])*value(dd[1]));
          }
          const double fa = sf.disc ? (az - sf.c) : (ra*ra - sf.c*sf.c);
          if (fa*f <= 0.0) sh = sm; else sl = sm;
          double sn = (std::fabs(df) > 1.0e-30) ? sm - f/df : 0.5*(sl + sh);
          if (!(sn > sl && sn < sh)) sn = 0.5*(sl + sh);
          if (std::fabs(sn - sm) < 1.0e-14) { sm = sn; break; }
          sm = sn;
        }
        Eigen::Matrix<T, 3, 1> pp, dd;
        hermite(x0[q], v0[q], S[q].x, v1[q], h, T(sm), pp, dd);
        T g = sf.disc ? (pp[2] - T(sf.c))
                      : (pp[0]*pp[0] + pp[1]*pp[1] - T(sf.c*sf.c));
        T dg = sf.disc ? dd[2] : T(2.0)*(pp[0]*dd[0] + pp[1]*dd[1]);
        T sfin = T(sm);
        if (std::fabs(value(dg)) > 1.0e-30) sfin = sfin - g/dg;
        hermite(x0[q], v0[q], S[q].x, v1[q], h, sfin, pp, dd);
        cx[q][j].push_back(pp[0]);
        cy[q][j].push_back(pp[1]);
        cz[q][j].push_back(pp[2]);
      }
    }
    if (all_out && out_prev) break;
    out_prev = all_out;
  }

  for (int q = 0; q < 2; ++q) {
    const std::vector<Hit>& hs = (q == 0) ? h1 : h2;
    const std::vector<int>& ix = (q == 0) ? i1 : i2;
    const int off = (q == 0) ? 0 : 2*n1;
    for (std::size_t hh = 0; hh < hs.size(); ++hh) {
      const Hit& H = hs[hh];
      const int j = ix[hh];
      const double rh = std::hypot(H.x, H.y);
      const T pxh(-H.y/rh), pyh(H.x/rh);
      const T srp(H.sig_rphi*scale), slg(H.sig_long*scale);
      const double rhit = std::hypot(H.x, H.y);
      // The second coordinate is z on a cylinder and r on a disc.
      auto longOf = [&](const T& cxk, const T& cyk, const T& czk) {
        return H.endcap ? (sqrt(cxk*cxk + cyk*cyk) - T(rhit))/slg
                        : (czk - T(H.z))/slg;
      };
      double best = std::numeric_limits<double>::infinity();
      int kbest = -1;
      for (std::size_t k = 0; k < cx[q][j].size(); ++k) {
        const double drp = ((value(cx[q][j][k]) - H.x)*value(pxh)
                            + (value(cy[q][j][k]) - H.y)*value(pyh))
                           /value(srp);
        const double dlg =
            value(longOf(cx[q][j][k], cy[q][j][k], cz[q][j][k]));
        const double d = drp*drp + dlg*dlg;
        if (d < best) { best = d; kbest = int(k); }
      }
      if (kbest >= 0) {
        res[off + 2*(int)hh] = ((cx[q][j][kbest] - T(H.x))*pxh
                                + (cy[q][j][kbest] - T(H.y))*pyh)/srp;
        res[off + 2*(int)hh + 1] =
            longOf(cx[q][j][kbest], cy[q][j][kbest], cz[q][j][kbest]);
      } else if (std::isfinite(dnear[q][j])) {
        const T fr = ((nx[q][j] - T(H.x))*pxh + (ny[q][j] - T(H.y))*pyh)/srp;
        const T flg = longOf(nx[q][j], ny[q][j], nz[q][j]);
        const Surface& sf = surfaces[j];
        const T fd = sf.disc
            ? abs(nz[q][j] - T(sf.c))/T(scale)
            : abs(sqrt(nx[q][j]*nx[q][j] + ny[q][j]*ny[q][j])
                  - T(sf.c))/T(scale);
        const T qd = sqrt(fr*fr + fd*fd);
        res[off + 2*(int)hh] = (value(fr) >= 0.0) ? qd : -qd;
        res[off + 2*(int)hh + 1] = flg;
      }
    }
  }
  return true;
}

}  // namespace InDet::QuirkFit
#endif
