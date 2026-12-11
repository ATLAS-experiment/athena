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
  std::vector<Surface> surfaces;          // distinct surfaces the hits lie on
  std::vector<int> idx1, idx2;            // surface index per hit
  int nres() const { return 2*int(hits1.size() + hits2.size()); }
};

// Modules are planar and tilted, so hits on one layer do not share a radius.
// Grouping them within a tolerance keeps one surface per layer: using each
// hit's own radius would create near duplicate surfaces, which both
// misdescribes the geometry and multiplies the crossings to solve for.
constexpr double SURFACE_MERGE_MM = 8.0;

inline void buildIndex(Event& ev) {
  std::vector<std::pair<bool, double>> k;
  for (const Hit& h : ev.hits1) k.emplace_back(h.endcap, h.surf());
  for (const Hit& h : ev.hits2) k.emplace_back(h.endcap, h.surf());
  std::sort(k.begin(), k.end());

  // one surface per group, placed at the mean of the group
  ev.surfaces.clear();
  std::size_t i = 0;
  while (i < k.size()) {
    std::size_t j = i;
    double sum = 0.0;
    while (j < k.size() && k[j].first == k[i].first &&
           k[j].second - k[i].second < SURFACE_MERGE_MM) {
      sum += k[j].second;
      ++j;
    }
    ev.surfaces.push_back(Surface{sum/double(j - i), k[i].first});
    i = j;
  }

  auto idx = [&](const std::vector<Hit>& hs, std::vector<int>& out) {
    out.clear();
    for (const Hit& h : hs) {
      int best = 0;
      double bd = std::numeric_limits<double>::max();
      for (std::size_t s = 0; s < ev.surfaces.size(); ++s) {
        if (ev.surfaces[s].disc != h.endcap) continue;
        const double d = std::fabs(ev.surfaces[s].c - h.surf());
        if (d < bd) { bd = d; best = int(s); }
      }
      out.push_back(best);
    }
  };
  idx(ev.hits1, ev.idx1);
  idx(ev.hits2, ev.idx2);
}

// Gradient of the two residuals of one hit, at a crossing already located.
inline void hitJacobian(const PairKin<Dual>& KD, const Eigen::Vector3d& vtx,
                        double s, const Hit& H, const Match& M,
                        const Surface& surf, double scale,
                        int np, double* jrow0, double* jrow1) {
  using namespace detail;
  const double rh = std::hypot(H.x, H.y);
  const double pxh = -H.y/rh, pyh = H.x/rh;
  const Dual srp = Dual(H.sig_rphi*scale), slg = Dual(H.sig_long*scale);

  Dual t(M.t);
  if (M.crossed) {
    // One Newton step in dual arithmetic gives the implicit derivative; the
    // value is unchanged.
    Dual x, y, z;
    posAt(KD, vtx, s, t, M.ph, x, y, z);
    Dual u, ud;
    waveform(KD, t, M.ph, u, ud);
    Dual g, dg;
    if (surf.disc) {
      g = z - Dual(surf.c);
      dg = KD.d[2] + Dual(s)*ud*KD.w[2];
    } else {
      const Dual vx = KD.d[0] + Dual(s)*ud*KD.w[0];
      const Dual vy = KD.d[1] + Dual(s)*ud*KD.w[1];
      g = x*x + y*y - Dual(surf.c*surf.c);
      dg = Dual(2.0)*(x*vx + y*vy);
    }
    if (std::fabs(dg.v) > 1.0e-30) t = t - g/dg;
  }
  Dual x, y, z;
  posAt(KD, vtx, s, t, M.ph, x, y, z);

  const Dual fr = ((x - Dual(H.x))*Dual(pxh) + (y - Dual(H.y))*Dual(pyh))/srp;
  const Dual flg = surf.disc ? (sqrt(x*x + y*y) - Dual(rh))/slg
                             : (z - Dual(H.z))/slg;
  Dual r0, r1;
  if (M.crossed) {
    r0 = fr;
    r1 = flg;
  } else {
    const Dual fd = surf.disc
        ? abs(z - Dual(surf.c))/Dual(scale)
        : abs(sqrt(x*x + y*y) - Dual(surf.c))/Dual(scale);
    const Dual q = sqrt(fr*fr + fd*fd);
    r0 = (fr.v >= 0.0) ? q : -q;
    r1 = flg;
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
    CrossTable c1 = findCrossings(K, ev.vertex, +1.0, ev.surfaces, o);
    CrossTable c2 = findCrossings(K, ev.vertex, -1.0, ev.surfaces, o);
    ok = c1.ok && c2.ok;
    if (ok) {
      matchHits(K, ev.vertex, +1.0, ev.hits1, ev.idx1, c1, scale, m1, res, 0);
      matchHits(K, ev.vertex, -1.0, ev.hits2, ev.idx2, c2, scale, m2, res,
                2*int(ev.hits1.size()));
    }
  } else if (ok) {
    if (!jac) {
      ok = fieldPass<double>(par, np, m0, ev.hits1, ev.hits2, ev.idx1, ev.idx2,
                             ev.surfaces, ev.vertex, scale, o, res);
    } else {
      Dual pd[NPMAX], rd[2*256];
      if (nr > 2*256) return false;
      for (int i = 0; i < np; ++i) pd[i] = Dual::var(par[i], i);
      ok = fieldPass<Dual>(pd, np, m0, ev.hits1, ev.hits2, ev.idx1, ev.idx2,
                           ev.surfaces, ev.vertex, scale, o, rd);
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
                ev.surfaces[ev.idx1[h]], scale, np,
                &jac[(2*h)*np], &jac[(2*h + 1)*np]);
  }
  const int off = 2*n1;
  const int n2 = int(ev.hits2.size());
  for (int h = 0; h < n2; ++h) {
    if (!m2[h].valid) continue;
    hitJacobian(KD, ev.vertex, -1.0, ev.hits2[h], m2[h],
                ev.surfaces[ev.idx2[h]], scale, np,
                &jac[(off + 2*h)*np], &jac[(off + 2*h + 1)*np]);
  }
  for (int k = 0; k < nr*np; ++k)
    if (!std::isfinite(jac[k])) jac[k] = 0.0;
  return true;
}

}  // namespace InDet::QuirkFit
#endif
