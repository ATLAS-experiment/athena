/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
// Multistart fit without an external starting point. The geometry is taken
// from the space points, the tension, boost and oscillation angle are scanned,
// each starting point is annealed briefly, and the best candidates are refined
// at full sampling.
#ifndef INDETQUIRKTRACKING_QUIRKSCAN_H
#define INDETQUIRKTRACKING_QUIRKSCAN_H

#include <algorithm>
#include <array>
#include <limits>
#include <vector>
#include "QuirkSeed.h"
#include "QuirkSolver.h"

namespace InDet::QuirkFit {

struct ScanConfig {
  // Tension rungs in log10(sigma/m), sigma in MeV/mm and m in MeV. The hits
  // fix sigma/m, so placing the rungs there makes the scan independent of the
  // mass it is given.
  double log_sigma_over_m_lo = -3.2, log_sigma_over_m_hi = -0.8;
  int n_sigma = 8;
  std::vector<double> gb_list{0.4, 0.8, 1.6};
  std::vector<double> phi_list{0.5, 1.1, 1.7, 2.3};
  int n_keep = 4;
  int max_nfev = 40;
  int max_nfev_fine = 400;
  double coarse_h = 1.5;      // bracketing resolution of the coarse pass, mm
  double fine_h = 0.35;
  double coarse_dt_field = 0.0;   // 0 keeps the value already in FitOpts
  double fine_dt_field = 0.0;
  // Field for the coarse multistart. Negative inherits the fine pass. Zero
  // uses the field free closed form and applies the field only to the
  // candidates that are refined.
  double coarse_bz = -1.0;
  // Continuation in the tension. Each rung is started both from the geometry
  // and from the result at the rung below, keeping the better. A trajectory of
  // short period has local minima one period apart, where the quality of the
  // starting point determines convergence.
  int ladder = 1;             // 1 walks the tension grid warm started
  // The number of rungs required depends on the tension, which is what is
  // being measured, so a finer ladder is run only where the first pass
  // returns a chi2/ndof above escalate_chi2.
  int n_sigma_escalate = 48;  // rungs on the second pass, 0 turns it off
  double escalate_chi2 = 2.0; // first pass chi2/ndof above this escalates
};

// A starting point whose fit failed. Only ever compared and sorted, never
// used in arithmetic.
constexpr double CHI2_FAILED = std::numeric_limits<double>::infinity();

const double SHORT_SCHEDULE[3] = {1000.0, 100.0, 10.0};
const double FULL_SCHEDULE[8] = {3000.0, 1000.0, 300.0, 100.0, 30.0, 10.0,
                                 3.0, 1.0};

struct ScanResult {
  double x[NPMAX]{};
  double chi2{0.0}, chi2ndof{0.0};
  int ndof{1}, n_start{0};
  Geometry geo;
  bool ok{false};
};

inline ScanResult scanFitOnce(const Event& ev, double m0, int np,
                              const ScanConfig& cfg, const FitOpts& o) {
  ScanResult out;
  out.geo = geometry(ev);
  if (!out.geo.ok) return out;

  const double lo = cfg.log_sigma_over_m_lo + std::log10(m0);
  const double hi = cfg.log_sigma_over_m_hi + std::log10(m0);
  std::vector<double> ls(cfg.n_sigma);
  for (int i = 0; i < cfg.n_sigma; ++i)
    ls[i] = (cfg.n_sigma == 1) ? 0.5*(lo + hi)
                               : lo + (hi - lo)*double(i)/double(cfg.n_sigma - 1);

  struct Start { double ls, gb, phi; };
  std::vector<Start> starts;
  for (double a : ls)
    for (double b : cfg.gb_list)
      for (double c : cfg.phi_list) starts.push_back({a, b, c});
  const int ns = int(starts.size());
  out.n_start = ns;

  FitOpts oc = o; oc.h_brack = cfg.coarse_h;
  FitOpts of = o; of.h_brack = cfg.fine_h;
  if (cfg.coarse_dt_field > 0.0) oc.dt_field = cfg.coarse_dt_field;
  if (cfg.fine_dt_field > 0.0) of.dt_field = cfg.fine_dt_field;
  if (cfg.coarse_bz >= 0.0) oc.bz = cfg.coarse_bz;

  // Field free the mass is exactly degenerate, so it is held at m0 for a
  // field free coarse pass and released again for the fine fit.
  const int np_coarse = (oc.bz == 0.0) ? std::min(np, 7) : np;

  std::vector<double> chi(ns, CHI2_FAILED);
  std::vector<std::array<double, NPMAX>> xs(ns);

  if (!cfg.ladder) {
    for (int i = 0; i < ns; ++i) {
      double p[NPMAX] = {};
      parFromGeometry(out.geo, starts[i].ls, starts[i].gb, m0, starts[i].phi, p);
      if (np > 7) p[7] = std::log10(m0);
      LmResult r = annealFit(p, np_coarse, ev, m0, SHORT_SCHEDULE, 3, oc,
                             cfg.max_nfev);
      chi[i] = (r.ok && std::isfinite(r.chi2ndof)) ? r.chi2ndof : CHI2_FAILED;
      for (int k = 0; k < np; ++k) xs[i][k] = (k < np_coarse) ? r.x[k] : p[k];
    }
  } else {
    const int nchain = int(cfg.gb_list.size()*cfg.phi_list.size());
    const int nls = cfg.n_sigma;
    for (int c = 0; c < nchain; ++c) {
      const int ig = c/int(cfg.phi_list.size());
      const int ip = c%int(cfg.phi_list.size());
      double warm[NPMAX] = {};
      bool have = false;
      for (int j = 0; j < nls; ++j) {
        const int idx = j*nchain + ig*int(cfg.phi_list.size()) + ip;
        double p[NPMAX] = {};
        parFromGeometry(out.geo, ls[j], cfg.gb_list[ig], m0,
                        cfg.phi_list[ip], p);
        if (np > 7) p[7] = std::log10(m0);
        double cold[NPMAX] = {};
        for (int k = 0; k < np; ++k) cold[k] = p[k];
        LmResult r = annealFit(cold, np_coarse, ev, m0, SHORT_SCHEDULE, 3, oc,
                               cfg.max_nfev);
        double best = (r.ok && std::isfinite(r.chi2ndof)) ? r.chi2ndof : CHI2_FAILED;
        std::array<double, NPMAX> bx{};
        for (int k = 0; k < np; ++k) bx[k] = (k < np_coarse) ? r.x[k] : p[k];
        if (have) {
          double w[NPMAX];
          for (int k = 0; k < np; ++k) w[k] = warm[k];
          w[6] = ls[j];
          LmResult rw = annealFit(w, np_coarse, ev, m0, SHORT_SCHEDULE, 3, oc,
                                  cfg.max_nfev);
          const double cw = (rw.ok && std::isfinite(rw.chi2ndof))
                            ? rw.chi2ndof : CHI2_FAILED;
          if (cw < best) {
            best = cw;
            for (int k = 0; k < np; ++k) bx[k] = rw.x[k];
          }
        }
        chi[idx] = best;
        xs[idx] = bx;
        for (int k = 0; k < np; ++k) warm[k] = bx[k];
        have = std::isfinite(best);
      }
    }
  }

  std::vector<int> ord(ns);
  for (int i = 0; i < ns; ++i) ord[i] = i;
  std::sort(ord.begin(), ord.end(),
            [&](int a, int b) { return chi[a] < chi[b]; });

  const int nk = std::min(cfg.n_keep, ns);
  std::vector<double> fchi(nk, CHI2_FAILED);
  std::vector<std::array<double, NPMAX>> fx(nk);
  for (int i = 0; i < nk; ++i) {
    LmResult r = annealFit(xs[ord[i]].data(), np, ev, m0, FULL_SCHEDULE, 8, of,
                           cfg.max_nfev_fine);
    fchi[i] = (r.ok && std::isfinite(r.chi2ndof)) ? r.chi2ndof : CHI2_FAILED;
    for (int k = 0; k < np; ++k) fx[i][k] = r.x[k];
  }
  int best = 0;
  for (int i = 1; i < nk; ++i) if (fchi[i] < fchi[best]) best = i;
  if (!std::isfinite(fchi[best])) return out;
  for (int k = 0; k < np; ++k) out.x[k] = fx[best][k];
  out.ndof = std::max(ev.nres() - np, 1);
  out.chi2ndof = fchi[best];
  out.chi2 = out.chi2ndof*out.ndof;
  out.ok = true;
  return out;
}

inline ScanResult scanFit(const Event& ev, double m0, int np,
                          const ScanConfig& cfg, const FitOpts& o) {
  ScanResult r = scanFitOnce(ev, m0, np, cfg, o);
  if (cfg.n_sigma_escalate <= cfg.n_sigma) return r;
  if (r.ok && r.chi2ndof <= cfg.escalate_chi2) return r;
  ScanConfig c2 = cfg;
  c2.n_sigma = cfg.n_sigma_escalate;
  ScanResult r2 = scanFitOnce(ev, m0, np, c2, o);
  if (!r.ok) return r2;
  if (!r2.ok) return r;
  return (r2.chi2ndof < r.chi2ndof) ? r2 : r;
}

}  // namespace InDet::QuirkFit
#endif
