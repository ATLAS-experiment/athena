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
#include <cmath>
#include <limits>
#include <numeric>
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
  std::vector<double> gb_list{0.4, 0.8, 1.6};    // gamma*beta of the pair
  std::vector<double> phi_list{0.5, 1.1, 1.7, 2.3};
  int n_keep = 2;               // candidates refined at full sampling
  int max_nfev = 10;            // per coarse annealing stage
  int max_nfev_fine = 200;
  double coarse_step = 10.0;    // path sampling of the multistart, mm
  double fine_step = 2.0;
};

struct ScanResult {
  Par x{Par::Zero()};
  double chi2{0.0}, chi2ndof{0.0};
  int ndof{1}, n_start{0};
  Geometry geo;
  bool ok{false};
};

constexpr std::array<double, 3> SHORT_SCHEDULE{1000.0, 100.0, 10.0};
constexpr std::array<double, 8> FULL_SCHEDULE{3000.0, 1000.0, 300.0, 100.0,
                                              30.0, 10.0, 3.0, 1.0};

inline ScanResult scanFit(const Event& ev, double m0, const ScanConfig& cfg,
                          const FitOpts& o) {
  ScanResult out;
  out.geo = geometry(ev);
  if (!out.geo.ok) return out;

  const double lo = cfg.log_sigma_over_m_lo + std::log10(m0);
  const double hi = cfg.log_sigma_over_m_hi + std::log10(m0);
  const int nls = cfg.n_sigma;
  auto rung = [&](int j) {
    return (nls == 1) ? 0.5*(lo + hi) : lo + (hi - lo)*double(j)/double(nls - 1);
  };
  FitOpts oc = o; oc.step = cfg.coarse_step;
  FitOpts of = o; of.step = cfg.fine_step;

  struct Cand {
    double chi2ndof{std::numeric_limits<double>::infinity()};
    Par x{Par::Zero()};
  };
  auto fit = [&](const Par& p, auto schedule, const FitOpts& opts, int nfev) {
    const LmResult r = annealFit(p, ev, m0, schedule, opts, nfev);
    Cand c;
    c.x = r.x;
    if (r.ok && std::isfinite(r.chi2ndof)) c.chi2ndof = r.chi2ndof;
    return c;
  };

  // Each (boost, phase) chain walks up the tension rungs. A rung starts both
  // from the geometry and from the previous rung's result, keeping the better:
  // a short period trajectory has local minima one period apart, where the
  // starting point decides convergence.
  const int nchain = int(cfg.gb_list.size()*cfg.phi_list.size());
  std::vector<Cand> cands(std::size_t(nchain*nls));
  for (int c = 0; c < nchain; ++c) {
    const double gb = cfg.gb_list[c/cfg.phi_list.size()];
    const double phi = cfg.phi_list[c%cfg.phi_list.size()];
    const Cand* prev = nullptr;
    for (int j = 0; j < nls; ++j) {
      Cand best = fit(parFromGeometry(out.geo, rung(j), gb, m0, phi),
                      SHORT_SCHEDULE, oc, cfg.max_nfev);
      if (prev) {
        Par warm = prev->x;
        warm[6] = rung(j);
        const Cand cw = fit(warm, SHORT_SCHEDULE, oc, cfg.max_nfev);
        if (cw.chi2ndof < best.chi2ndof) best = cw;
      }
      Cand& slot = cands[std::size_t(j*nchain + c)];
      slot = best;
      prev = std::isfinite(slot.chi2ndof) ? &slot : nullptr;
    }
  }
  out.n_start = int(cands.size());

  std::vector<std::size_t> ord(cands.size());
  std::iota(ord.begin(), ord.end(), 0);
  std::sort(ord.begin(), ord.end(), [&](std::size_t a, std::size_t b) {
    return cands[a].chi2ndof < cands[b].chi2ndof;
  });

  Cand best;
  for (std::size_t i = 0; i < std::min<std::size_t>(cfg.n_keep, ord.size()); ++i) {
    const Cand c = fit(cands[ord[i]].x, FULL_SCHEDULE, of, cfg.max_nfev_fine);
    if (c.chi2ndof < best.chi2ndof) best = c;
  }
  if (!std::isfinite(best.chi2ndof)) return out;
  out.x = best.x;
  out.ndof = std::max(ev.nres() - NP, 1);
  out.chi2ndof = best.chi2ndof;
  out.chi2 = out.chi2ndof*out.ndof;
  out.ok = true;
  return out;
}

}  // namespace InDet::QuirkFit
#endif
