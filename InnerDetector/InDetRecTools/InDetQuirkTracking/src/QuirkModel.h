/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
// The residual vector and its exact Jacobian for one event.
#ifndef INDETQUIRKTRACKING_QUIRKMODEL_H
#define INDETQUIRKTRACKING_QUIRKMODEL_H

#include "QuirkResiduals.h"
#include "QuirkFieldPath.h"

namespace InDet::QuirkFit {

struct Event {
  std::vector<Hit> hits1, hits2;
  Eigen::Vector3d vertex{Eigen::Vector3d::Zero()};
  std::vector<double> radii;              // distinct layer radii, sorted
  std::vector<int> idx1, idx2;            // radius index per hit
  int nres() const { return 2*int(hits1.size() + hits2.size()); }
};

inline void buildIndex(Event& ev) {
  std::vector<double> r;
  for (const Hit& h : ev.hits1) r.push_back(h.rlay);
  for (const Hit& h : ev.hits2) r.push_back(h.rlay);
  std::sort(r.begin(), r.end());
  r.erase(std::unique(r.begin(), r.end()), r.end());
  ev.radii = r;
  auto idx = [&](const std::vector<Hit>& hs, std::vector<int>& out) {
    out.clear();
    for (const Hit& h : hs)
      out.push_back(int(std::lower_bound(r.begin(), r.end(), h.rlay) - r.begin()));
  };
  idx(ev.hits1, ev.idx1);
  idx(ev.hits2, ev.idx2);
}

// Gradient of the two residuals of one hit, at a crossing already located.
inline void hitJacobian(const PairKin<Dual>& KD, const Eigen::Vector3d& vtx, double s,
                        const Hit& H, const Match& M, double R, double scale,
                        int np, double* jrow0, double* jrow1) {
  using namespace detail;
  const double rh = std::hypot(H.x, H.y);
  const double pxh = -H.y/rh, pyh = H.x/rh;
  const Dual srp = Dual(H.sig_rphi*scale), sz = Dual(H.sig_z*scale);

  Dual t(M.t);
  if (M.crossed) {
    // One Newton step in dual arithmetic gives the implicit derivative; the
    // value is unchanged.
    Dual x, y, z;
    posAt(KD, vtx, s, t, M.ph, x, y, z);
    Dual u, ud;
    waveform(KD, t, M.ph, u, ud);
    const Dual vx = KD.d[0] + Dual(s)*ud*KD.w[0];
    const Dual vy = KD.d[1] + Dual(s)*ud*KD.w[1];
    const Dual g = x*x + y*y - Dual(R*R);
    const Dual dg = Dual(2.0)*(x*vx + y*vy);
    if (std::fabs(dg.v) > 1.0e-30) t = t - g/dg;
  }
  Dual x, y, z;
  posAt(KD, vtx, s, t, M.ph, x, y, z);
  Dual r0, r1;
  if (M.crossed) {
    r0 = ((x - Dual(H.x))*Dual(pxh) + (y - Dual(H.y))*Dual(pyh))/srp;
    r1 = (z - Dual(H.z))/sz;
  } else {
    const Dual fr = ((x - Dual(H.x))*Dual(pxh) + (y - Dual(H.y))*Dual(pyh))/srp;
    const Dual fz = (z - Dual(H.z))/sz;
    const Dual fd = abs(sqrt(x*x + y*y) - Dual(R))/Dual(scale);
    const Dual q = sqrt(fr*fr + fd*fd);
    r0 = (fr.v >= 0.0) ? q : -q;
    r1 = fz;
  }
  for (int i = 0; i < np; ++i) { jrow0[i] = r0.d[i]; jrow1[i] = r1.d[i]; }
}

// res must hold ev.nres() entries; jac, if not null, ev.nres()*np row major.
// Returns false if the parameters give no usable trajectory.
inline bool evaluate(const double* par, int np, const Event& ev, double m0,
                     double scale, const FitOpts& o, double* res, double* jac) {
  const int nr = ev.nres();
  PairKin<double> K = buildKin<double>(par, np, m0);
  std::vector<Match> m1, m2;

  bool ok = K.ok;
  if (ok && o.bz == 0.0) {
    CrossTable c1 = findCrossings(K, ev.vertex, +1.0, ev.radii, o);
    CrossTable c2 = findCrossings(K, ev.vertex, -1.0, ev.radii, o);
    ok = c1.ok && c2.ok;
    if (ok) {
      matchHits(K, ev.vertex, +1.0, ev.hits1, ev.idx1, c1, scale, m1, res, 0);
      matchHits(K, ev.vertex, -1.0, ev.hits2, ev.idx2, c2, scale, m2, res,
                2*int(ev.hits1.size()));
    }
  } else if (ok) {
    if (!jac) {
      ok = fieldPass<double>(par, np, m0, ev.hits1, ev.hits2, ev.idx1, ev.idx2,
                             ev.radii, ev.vertex, scale, o, res);
    } else {
      Dual pd[NPMAX], rd[2*256];
      if (nr > 2*256) return false;
      for (int i = 0; i < np; ++i) pd[i] = Dual::var(par[i], i);
      ok = fieldPass<Dual>(pd, np, m0, ev.hits1, ev.hits2, ev.idx1, ev.idx2,
                           ev.radii, ev.vertex, scale, o, rd);
      for (int k = 0; k < nr; ++k) {
        res[k] = std::isfinite(rd[k].v) ? rd[k].v : BIGRES;
        for (int i = 0; i < np; ++i)
          jac[k*np + i] = std::isfinite(rd[k].d[i]) ? rd[k].d[i] : 0.0;
      }
    }
    if (!ok) {
      for (int k = 0; k < nr; ++k) res[k] = BIGRES;
      if (jac) for (int k = 0; k < nr*np; ++k) jac[k] = 0.0;
    }
    return ok;
  }

  if (!ok) {
    for (int k = 0; k < nr; ++k) res[k] = BIGRES;
    if (jac) for (int k = 0; k < nr*np; ++k) jac[k] = 0.0;
    return false;
  }
  for (int k = 0; k < nr; ++k)
    if (!std::isfinite(res[k])) res[k] = BIGRES;

  if (!jac) return true;

  Dual pd[NPMAX];
  for (int i = 0; i < np; ++i) pd[i] = Dual::var(par[i], i);
  PairKin<Dual> KD = buildKin<Dual>(pd, np, m0);
  for (int k = 0; k < nr*np; ++k) jac[k] = 0.0;
  if (!KD.ok) return true;

  const int n1 = int(ev.hits1.size());
  for (int h = 0; h < n1; ++h) {
    if (!m1[h].valid) continue;
    hitJacobian(KD, ev.vertex, +1.0, ev.hits1[h], m1[h],
                ev.radii[ev.idx1[h]], scale, np,
                &jac[(2*h)*np], &jac[(2*h + 1)*np]);
  }
  const int off = 2*n1;
  const int n2 = int(ev.hits2.size());
  for (int h = 0; h < n2; ++h) {
    if (!m2[h].valid) continue;
    hitJacobian(KD, ev.vertex, -1.0, ev.hits2[h], m2[h],
                ev.radii[ev.idx2[h]], scale, np,
                &jac[(off + 2*h)*np], &jac[(off + 2*h + 1)*np]);
  }
  for (int k = 0; k < nr*np; ++k)
    if (!std::isfinite(jac[k])) jac[k] = 0.0;
  return true;
}

}  // namespace InDet::QuirkFit
#endif
