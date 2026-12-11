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

constexpr double KAPPA = 0.299792458;   // MeV / (mm T)

template <class T>
struct State { T x[3], p[3]; };

template <class T>
inline void stringForce(const T v[3], const T uh[3], const T& sigma, T f[3]) {
  using std::sqrt;
  T vpar = v[0]*uh[0] + v[1]*uh[1] + v[2]*uh[2];
  T vp[3] = {v[0] - vpar*uh[0], v[1] - vpar*uh[1], v[2] - vpar*uh[2]};
  T vp2 = vp[0]*vp[0] + vp[1]*vp[1] + vp[2]*vp[2];
  T arg = T(1.0) - vp2;
  if (value(arg) < 1.0e-12) arg = T(1.0e-12);
  T g = sqrt(arg);
  T c = vpar/g;
  for (int i = 0; i < 3; ++i) f[i] = sigma*(g*uh[i] + c*vp[i]);
}

// The string axis is carried as state rather than recomputed from r2 - r1.
// The quirks cross twice per oscillation, where the separation vanishes and
// the derivative of (r2 - r1)/|r2 - r1| diverges. The direction is constant
// between crossings, so carrying it is exact.
template <class T>
inline void deriv(const State<T>& a, const State<T>& b, const T& m,
                  const T& sigma, const T ax[3], double dmin, double bz,
                  double q1, double q2, State<T>& da, State<T>& db) {
  using std::sqrt;
  T e1 = sqrt(a.p[0]*a.p[0] + a.p[1]*a.p[1] + a.p[2]*a.p[2] + m*m);
  T e2 = sqrt(b.p[0]*b.p[0] + b.p[1]*b.p[1] + b.p[2]*b.p[2] + m*m);
  T v1[3], v2[3];
  for (int i = 0; i < 3; ++i) { v1[i] = a.p[i]/e1; v2[i] = b.p[i]/e2; }

  T uh[3];
  T d[3], dn2(0.0);
  for (int i = 0; i < 3; ++i) { d[i] = b.x[i] - a.x[i]; dn2 += d[i]*d[i]; }
  if (value(dn2) > dmin*dmin) {
    T dn = sqrt(dn2);
    for (int i = 0; i < 3; ++i) uh[i] = d[i]/dn;
  } else {
    for (int i = 0; i < 3; ++i) uh[i] = ax[i];
  }
  T mu[3] = {-uh[0], -uh[1], -uh[2]};
  T f1[3], f2[3];
  stringForce(v1, uh, sigma, f1);
  stringForce(v2, mu, sigma, f2);
  f1[0] += T(q1*KAPPA*bz)*v1[1];  f1[1] -= T(q1*KAPPA*bz)*v1[0];
  f2[0] += T(q2*KAPPA*bz)*v2[1];  f2[1] -= T(q2*KAPPA*bz)*v2[0];
  for (int i = 0; i < 3; ++i) {
    da.x[i] = v1[i]; da.p[i] = f1[i];
    db.x[i] = v2[i]; db.p[i] = f2[i];
  }
}

template <class T>
inline void rk4Raw(State<T>& a, State<T>& b, const T& m, const T& sigma,
                   const T ax[3], double dmin, double bz, double q1, double q2,
                   const T& h) {
  State<T> k1a, k1b, k2a, k2b, k3a, k3b, k4a, k4b, ta, tb;
  const T h2 = h*T(0.5);
  deriv(a, b, m, sigma, ax, dmin, bz, q1, q2, k1a, k1b);
  for (int i = 0; i < 3; ++i) {
    ta.x[i] = a.x[i] + h2*k1a.x[i]; ta.p[i] = a.p[i] + h2*k1a.p[i];
    tb.x[i] = b.x[i] + h2*k1b.x[i]; tb.p[i] = b.p[i] + h2*k1b.p[i];
  }
  deriv(ta, tb, m, sigma, ax, dmin, bz, q1, q2, k2a, k2b);
  for (int i = 0; i < 3; ++i) {
    ta.x[i] = a.x[i] + h2*k2a.x[i]; ta.p[i] = a.p[i] + h2*k2a.p[i];
    tb.x[i] = b.x[i] + h2*k2b.x[i]; tb.p[i] = b.p[i] + h2*k2b.p[i];
  }
  deriv(ta, tb, m, sigma, ax, dmin, bz, q1, q2, k3a, k3b);
  for (int i = 0; i < 3; ++i) {
    ta.x[i] = a.x[i] + h*k3a.x[i]; ta.p[i] = a.p[i] + h*k3a.p[i];
    tb.x[i] = b.x[i] + h*k3b.x[i]; tb.p[i] = b.p[i] + h*k3b.p[i];
  }
  deriv(ta, tb, m, sigma, ax, dmin, bz, q1, q2, k4a, k4b);
  const T c = h/T(6.0);
  for (int i = 0; i < 3; ++i) {
    a.x[i] = a.x[i] + c*(k1a.x[i] + T(2.0)*k2a.x[i] + T(2.0)*k3a.x[i] + k4a.x[i]);
    a.p[i] = a.p[i] + c*(k1a.p[i] + T(2.0)*k2a.p[i] + T(2.0)*k3a.p[i] + k4a.p[i]);
    b.x[i] = b.x[i] + c*(k1b.x[i] + T(2.0)*k2b.x[i] + T(2.0)*k3b.x[i] + k4b.x[i]);
    b.p[i] = b.p[i] + c*(k1b.p[i] + T(2.0)*k2b.p[i] + T(2.0)*k3b.p[i] + k4b.p[i]);
  }
}

// A step containing a reversal of the string is only first order accurate.
// Terminating the step at the reversal and restarting there restores fourth
// order.
template <class T>
inline void rk4Step(State<T>& a, State<T>& b, const T& m, const T& sigma,
                    T axis[3], double bz, double q1, double q2, const T& h,
                    double dmin) {
  using std::sqrt;
  const State<T> a0 = a, b0 = b;
  rk4Raw(a, b, m, sigma, axis, dmin, bz, q1, q2, h);

  T sep(0.0);
  for (int i = 0; i < 3; ++i) sep += (b.x[i] - a.x[i])*axis[i];
#ifdef QUIRKFIT_NO_LANDING
  if (true) {
#else
  if (value(sep) >= 0.0) {
#endif
    T d[3], dn2(0.0);
    for (int i = 0; i < 3; ++i) { d[i] = b.x[i] - a.x[i]; dn2 += d[i]*d[i]; }
    if (value(dn2) > dmin*dmin) {
      T dn = sqrt(dn2);
      T sg = (value(sep) >= 0.0) ? T(1.0) : T(-1.0);
      for (int i = 0; i < 3; ++i) axis[i] = sg*d[i]/dn;
    }
    return;
  }

  T s0(0.0);
  for (int i = 0; i < 3; ++i) s0 += (b0.x[i] - a0.x[i])*axis[i];
  double lo = 0.0, hi = 1.0;
  double th = (value(s0) > 0.0 && value(s0) > value(sep))
              ? value(s0)/(value(s0) - value(sep)) : 0.5;
  for (int it = 0; it < 40; ++it) {
    State<T> ta = a0, tb = b0;
    rk4Raw(ta, tb, m, sigma, axis, dmin, bz, q1, q2, h*T(th));
    T sx(0.0);
    for (int i = 0; i < 3; ++i) sx += (tb.x[i] - ta.x[i])*axis[i];
    if (value(sx) > 0.0) lo = th; else hi = th;
    if (hi - lo < 1.0e-13) break;
    th = 0.5*(lo + hi);
  }
  State<T> ta = a0, tb = b0;
  rk4Raw(ta, tb, m, sigma, axis, dmin, bz, q1, q2, h*T(lo));
  T sx(0.0), vx(0.0);
  T e1 = sqrt(ta.p[0]*ta.p[0] + ta.p[1]*ta.p[1] + ta.p[2]*ta.p[2] + m*m);
  T e2 = sqrt(tb.p[0]*tb.p[0] + tb.p[1]*tb.p[1] + tb.p[2]*tb.p[2] + m*m);
  for (int i = 0; i < 3; ++i) {
    sx += (tb.x[i] - ta.x[i])*axis[i];
    vx += (tb.p[i]/e2 - ta.p[i]/e1)*axis[i];
  }
  T frac(lo);
  if (std::fabs(value(vx)*value(h)) > 1.0e-30) frac = frac - sx/(vx*h);

  a = a0; b = b0;
  rk4Raw(a, b, m, sigma, axis, dmin, bz, q1, q2, h*frac);
  for (int i = 0; i < 3; ++i) axis[i] = -axis[i];      // the string reverses
  rk4Raw(a, b, m, sigma, axis, dmin, bz, q1, q2, h*(T(1.0) - frac));
}


// A crossing of one layer, as the position and velocity there.
template <class T>
struct FCross { T x, y, z; };

// Cubic Hermite in the step, solved for r^2 = R^2. Fourth order accurate, so
// the crossing is located to better than the integration step.
template <class T>
inline void hermite(const T x0[3], const T v0[3], const T x1[3], const T v1[3],
                    double h, const T& s, T out[3], T dout[3]) {
  const T s2 = s*s, s3 = s2*s;
  const T h00 = T(2.0)*s3 - T(3.0)*s2 + T(1.0);
  const T h10 = s3 - T(2.0)*s2 + s;
  const T h01 = T(-2.0)*s3 + T(3.0)*s2;
  const T h11 = s3 - s2;
  const T g00 = T(6.0)*s2 - T(6.0)*s;
  const T g10 = T(3.0)*s2 - T(4.0)*s + T(1.0);
  const T g01 = T(-6.0)*s2 + T(6.0)*s;
  const T g11 = T(3.0)*s2 - T(2.0)*s;
  for (int i = 0; i < 3; ++i) {
    out[i]  = h00*x0[i] + T(h)*h10*v0[i] + h01*x1[i] + T(h)*h11*v1[i];
    dout[i] = g00*x0[i] + T(h)*g10*v0[i] + g01*x1[i] + T(h)*g11*v1[i];
  }
}


// Integrate the pair through the field, keeping only the layer crossings.
template <class T>
inline bool fieldPass(const T* par, int np, double massFixed,
                      const std::vector<Hit>& h1, const std::vector<Hit>& h2,
                      const std::vector<int>& i1, const std::vector<int>& i2,
                      const std::vector<double>& radii, const Vec3& vtx,
                      double scale, const FitOpts& o, T* res) {
  using std::sqrt;
  const std::size_t nr = radii.size();
  const int n1 = int(h1.size()), n2 = int(h2.size());
  for (int k = 0; k < 2*(n1 + n2); ++k) res[k] = T(BIGRES);

  T sigma = pow10(par[6]);
  T m = (np > 7) ? pow10(par[7]) : T(massFixed);
  if (!(value(sigma) > 0.0) || !(value(m) > 0.0)) return false;

  State<T> S[2];
  for (int q = 0; q < 2; ++q) {
    S[q].x[0] = T(vtx.x); S[q].x[1] = T(vtx.y); S[q].x[2] = T(vtx.z);
    for (int i = 0; i < 3; ++i) S[q].p[i] = par[3*q + i]*T(1000.0);
  }

  double pm[2] = {0.0, 0.0}, en[2];
  for (int q = 0; q < 2; ++q) {
    double s2 = 0.0;
    for (int i = 0; i < 3; ++i) { double v = value(S[q].p[i]); s2 += v*v; }
    pm[q] = std::sqrt(s2);
    en[q] = std::hypot(pm[q], value(m));
  }
  const double esum = en[0] + en[1];
  double bb = 0.0;
  for (int i = 0; i < 3; ++i) {
    const double v = (value(S[0].p[i]) + value(S[1].p[i]))/esum;
    bb += v*v;
  }
  const double bmag = std::sqrt(bb);
  if (!(bmag > 1.0e-9) || bmag >= 1.0) return false;
  const double gam = 1.0/std::sqrt(1.0 - bb);
  const double p0 = pm[0]*std::sqrt(std::max(1.0 - bb, 1.0e-12));
  const double tau_lab = gam*4.0*std::max(p0, 1.0)/value(sigma);
  double h = std::min(o.dt_field, tau_lab/o.n_per_osc);
  if (!(h > 0.0) || !std::isfinite(h)) return false;

  // At the vertex the quirks coincide, so the axis starts along the relative
  // momentum.
  T axis[3];
  {
    using std::sqrt;
    T u[3], un2(0.0);
    for (int i = 0; i < 3; ++i) {
      u[i] = S[1].p[i] - S[0].p[i];
      un2 += u[i]*u[i];
    }
    if (!(value(un2) > 0.0)) return false;
    T un = sqrt(un2);
    for (int i = 0; i < 3; ++i) axis[i] = u[i]/un;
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

  T x0[2][3], v0[2][3], v1[2][3];
  auto vel = [&](const State<T>& st, T out[3]) {
    T e = sqrt(st.p[0]*st.p[0] + st.p[1]*st.p[1] + st.p[2]*st.p[2] + m*m);
    for (int i = 0; i < 3; ++i) out[i] = st.p[i]/e;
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
      const double lo = std::min(ra, rb), hi = std::max(ra, rb);
      for (std::size_t j = 0; j < nr; ++j) {
        const double R = radii[j];
        const double da = std::fabs(ra - R);
        if (da < dnear[q][j]) {
          dnear[q][j] = da;
          nx[q][j] = x0[q][0]; ny[q][j] = x0[q][1]; nz[q][j] = x0[q][2];
        }
        if (R < lo || R > hi) continue;
        if ((int)cx[q][j].size() >= o.max_cross) continue;
        double sl = 0.0, sh = 1.0, sm = 0.5;
        for (int it = 0; it < 50; ++it) {
          T pp[3], dd[3];
          hermite(x0[q], v0[q], S[q].x, v1[q], h, T(sm), pp, dd);
          const double f = value(pp[0])*value(pp[0]) + value(pp[1])*value(pp[1])
                           - R*R;
          const double df = 2.0*(value(pp[0])*value(dd[0])
                                 + value(pp[1])*value(dd[1]));
          if ((ra*ra - R*R)*f <= 0.0) sh = sm; else sl = sm;
          double sn = (std::fabs(df) > 1.0e-30) ? sm - f/df : 0.5*(sl + sh);
          if (!(sn > sl && sn < sh)) sn = 0.5*(sl + sh);
          if (std::fabs(sn - sm) < 1.0e-14) { sm = sn; break; }
          sm = sn;
        }
        T pp[3], dd[3];
        hermite(x0[q], v0[q], S[q].x, v1[q], h, T(sm), pp, dd);
        T g = pp[0]*pp[0] + pp[1]*pp[1] - T(R*R);
        T dg = T(2.0)*(pp[0]*dd[0] + pp[1]*dd[1]);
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
      const T srp(H.sig_rphi*scale), szz(H.sig_z*scale);
      double best = std::numeric_limits<double>::infinity();
      int kbest = -1;
      for (std::size_t k = 0; k < cx[q][j].size(); ++k) {
        const double drp = ((value(cx[q][j][k]) - H.x)*value(pxh)
                            + (value(cy[q][j][k]) - H.y)*value(pyh))
                           /value(srp);
        const double dz = (value(cz[q][j][k]) - H.z)/value(szz);
        const double d = drp*drp + dz*dz;
        if (d < best) { best = d; kbest = int(k); }
      }
      if (kbest >= 0) {
        res[off + 2*(int)hh] = ((cx[q][j][kbest] - T(H.x))*pxh
                                + (cy[q][j][kbest] - T(H.y))*pyh)/srp;
        res[off + 2*(int)hh + 1] = (cz[q][j][kbest] - T(H.z))/szz;
      } else if (std::isfinite(dnear[q][j])) {
        const T fr = ((nx[q][j] - T(H.x))*pxh + (ny[q][j] - T(H.y))*pyh)/srp;
        const T fz = (nz[q][j] - T(H.z))/szz;
        const T fd = abs(sqrt(nx[q][j]*nx[q][j] + ny[q][j]*ny[q][j])
                         - T(radii[j]))/T(scale);
        const T qd = sqrt(fr*fr + fd*fd);
        res[off + 2*(int)hh] = (value(fr) >= 0.0) ? qd : -qd;
        res[off + 2*(int)hh + 1] = fz;
      }
    }
  }
  return true;
}

}  // namespace InDet::QuirkFit
#endif
