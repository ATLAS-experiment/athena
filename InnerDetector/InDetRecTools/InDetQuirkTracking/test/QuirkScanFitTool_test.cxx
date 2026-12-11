/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
#undef NDEBUG
#include "CxxUtils/checker_macros.h"
ATLAS_NO_CHECK_FILE_THREAD_SAFETY;
// Self contained checks for the quirk fit. No input files.
//
//   1. at zero field the integrator reproduces the closed form, which shares
//      no code with it
//   2. the analytic Jacobian matches central differences, in both regimes
//   3. the chi2 does not depend on the bracketing step
//   4. a fit started away from a known answer returns to it
#include <cstdio>
#include <cmath>
#include <random>
#include "QuirkScan.h"

using namespace InDet::QuirkFit;

namespace {

int failures = 0;

void check(bool ok, const char* what, double got, double tol) {
  std::printf("  %-58s %12.3e  %s\n", what, got, ok ? "ok" : "FAILED");
  if (!ok) ++failures;
  (void)tol;
}

// Barrel cylinders and endcap discs, roughly the inner detector layout.
const double LAYERS[10] = {34.0, 70.0, 116.0, 172.0, 260.0, 360.0, 500.0,
                           660.0, 820.0, 1020.0};
const double SIG_RPHI[10] = {0.015, 0.015, 0.015, 0.015, 0.025, 0.025, 0.025,
                             0.025, 0.040, 0.040};
const double SIG_LONG[10] = {0.08, 0.08, 0.08, 0.08, 0.80, 0.80, 0.80, 0.80,
                             20.0, 20.0};
const double DISCS[6] = {495.0, 580.0, 650.0, 750.0, 850.0, 1000.0};
const double DISC_SIG_RPHI = 0.030;
const double DISC_SIG_LONG = 1.5;      // along r on a disc

std::vector<Surface> detectorSurfaces() {
  std::vector<Surface> sf;
  for (double R : LAYERS) sf.push_back(Surface{R, false});
  for (double Z : DISCS) {
    sf.push_back(Surface{Z, true});
    sf.push_back(Surface{-Z, true});
  }
  return sf;
}

// Build an event by laying hits on the model trajectory itself, so that the
// truth parameters give a chi2 of exactly zero and any departure is the
// fitter's.
Event makeEvent(const double* par, int np, double m0, const FitOpts& o,
                double smear, unsigned seed) {
  Event ev;
  ev.vertex = Eigen::Vector3d::Zero();
  std::mt19937 rng(seed);
  std::normal_distribution<double> g(0.0, 1.0);
  const std::vector<Surface> sf = detectorSurfaces();
  PairKin<double> K = buildKin<double>(par, np, m0);
  for (int q = 0; q < 2; ++q) {
    const double s = q ? -1.0 : 1.0;
    CrossTable C = findCrossings(K, ev.vertex, s, sf, o);
    std::vector<Hit>& out = q ? ev.hits2 : ev.hits1;
    for (std::size_t j = 0; j < sf.size(); ++j) {
      if (C.t[j].empty()) continue;
      const double t = C.t[j][0];        // the first pass through the surface
      double x, y, z;
      detail::posAt(K, ev.vertex, s, t, phaseOf(t, K), x, y, z);
      if (std::fabs(z) > 1500.0) continue;
      const double r = std::hypot(x, y);
      if (r < 1.0) continue;
      const double px = -y/r, py = x/r;
      const double srp = sf[j].disc ? DISC_SIG_RPHI : SIG_RPHI[j];
      const double slg = sf[j].disc ? DISC_SIG_LONG : SIG_LONG[j];
      // A disc only covers a range of radii.
      if (sf[j].disc && (r < 120.0 || r > 1050.0)) continue;
      const double drp = smear*srp*g(rng);
      Hit h{x + drp*px, y + drp*py, z, sf[j].disc ? 0.0 : sf[j].c,
            srp, slg, sf[j].disc};
      if (sf[j].disc) {
        // smear along r, the measured direction on a disc
        const double dr = smear*slg*g(rng);
        h.x += dr*x/r;
        h.y += dr*y/r;
      } else {
        h.z += smear*slg*g(rng);
      }
      out.push_back(h);
    }
  }
  buildIndex(ev);
  return ev;
}

double chi2ndof(const double* par, int np, const Event& ev, double m0,
                const FitOpts& o) {
  std::vector<double> r(ev.nres());
  evaluate(par, np, ev, m0, 1.0, o, r.data(), nullptr);
  double c = 0.0;
  for (double v : r) c += v*v;
  return c/std::max(ev.nres() - np, 1);
}

double jacError(const double* par, int np, const Event& ev, double m0,
                const FitOpts& o, double rel) {
  const int n = ev.nres();
  std::vector<double> r(n), J(std::size_t(n)*np), rp(n), rm(n);
  evaluate(par, np, ev, m0, 1.0, o, r.data(), J.data());
  std::vector<double> p(par, par + np);
  double worst = 0.0;
  for (int k = 0; k < np; ++k) {
    const double h = rel*std::max(1.0, std::fabs(par[k]));
    p[k] = par[k] + h;
    evaluate(p.data(), np, ev, m0, 1.0, o, rp.data(), nullptr);
    p[k] = par[k] - h;
    evaluate(p.data(), np, ev, m0, 1.0, o, rm.data(), nullptr);
    p[k] = par[k];
    // the median relative disagreement: individual entries can flip which
    // crossing they match under a finite step, which is the difference
    // quotient's problem and not the derivative's
    std::vector<double> e;
    for (int i = 0; i < n; ++i) {
      const double fd = (rp[i] - rm[i])/(2.0*h);
      e.push_back(std::fabs(J[std::size_t(i)*np + k] - fd)
                  /std::max(std::fabs(fd), 1.0));
    }
    std::sort(e.begin(), e.end());
    worst = std::max(worst, e[e.size()/2]);
  }
  return worst;
}

}  // namespace

int main() {
  // a definite, moderately boosted pair: 200 GeV quirks, 500 eV tension
  const double m = 200.0e3;
  const double sigma = 500.0*500.0*5.0677307e-3;   // Lambda^2 / hbar c
  double par[8];
  {
    const double pstar = 120.0e3;
    double n[3] = {0.3015, 0.9045, 0.3015}, be[3] = {0.5, 0.1, 0.35};
    const double b2 = be[0]*be[0] + be[1]*be[1] + be[2]*be[2];
    const double gam = 1.0/std::sqrt(1.0 - b2), k = (gam - 1.0)/b2;
    const double E = std::hypot(pstar, m);
    for (int q = 0; q < 2; ++q) {
      const double sg = q ? -1.0 : 1.0;
      double pr[3], dot = 0.0;
      for (int i = 0; i < 3; ++i) { pr[i] = sg*pstar*n[i]; dot += pr[i]*be[i]; }
      for (int i = 0; i < 3; ++i)
        par[3*q + i] = (pr[i] + (k*dot + gam*E)*be[i])/1000.0;
    }
    par[6] = std::log10(sigma);
    par[7] = std::log10(m);
  }
  std::printf("InDetQuirkTracking self test   sigma = %.4f MeV/mm\n\n", sigma);

  FitOpts of; of.h_brack = 1.0;
  Event ev = makeEvent(par, 8, m, of, 0.0, 12345);
  std::printf("event: %d + %d hits\n\n", (int)ev.hits1.size(),
              (int)ev.hits2.size());

  std::printf("1. the closed form is self consistent, and the integrator\n"
              "   reproduces it at zero field\n");
  const double c_closed = chi2ndof(par, 8, ev, m, of);
  check(c_closed < 1.0e-12, "chi2/ndof of the closed form on its own hits",
        c_closed, 1.0e-12);
  double cint[2] = {0.0, 0.0};
  {
    const double hs[2] = {0.20, 0.05};
    const double tol[2] = {0.10, 0.01};
    for (int i = 0; i < 2; ++i) {
      FitOpts ofi = of; ofi.bz = 1.0e-12; ofi.dt_field = hs[i];
      ofi.max_steps = 8000000; ofi.max_cross = 128;
      cint[i] = chi2ndof(par, 8, ev, m, ofi);
      char lbl[80];
      std::snprintf(lbl, sizeof lbl,
                    "chi2/ndof of the integrator at h = %.2f mm", hs[i]);
      check(cint[i] < tol[i], lbl, cint[i], tol[i]);
    }
    // a chi2 of 0.0024 on twenty unsmeared hits is a sub micron trajectory,
    // which is what the step has to deliver against a 15 micron pixel
    check(cint[1] < 0.3*cint[0], "and it shrinks with the step",
          cint[1]/std::max(cint[0], 1.0e-300), 0.3);
  }

  std::printf("\n2. the chi2 does not depend on the bracketing step\n");
  {
    FitOpts a = of; a.h_brack = 8.0;
    FitOpts b = of; b.h_brack = 0.1;
    Event e2 = makeEvent(par, 8, m, of, 1.0, 999);
    const double ca = chi2ndof(par, 8, e2, m, a);
    const double cb = chi2ndof(par, 8, e2, m, b);
    check(std::fabs(ca - cb) < 1.0e-6*std::max(1.0, ca),
          "|chi2/ndof at 8 mm  -  chi2/ndof at 0.1 mm|",
          std::fabs(ca - cb), 1.0e-6);
  }

  std::printf("\n3. the analytic Jacobian matches central differences\n");
  {
    Event e2 = makeEvent(par, 8, m, of, 1.0, 999);
    const double e0 = jacError(par, 7, e2, m, of, 1.0e-6);
    check(e0 < 1.0e-5, "field free, median relative disagreement", e0, 1.0e-5);
    FitOpts ofb = of; ofb.bz = 2.0; ofb.dt_field = 0.10;
    ofb.max_steps = 8000000; ofb.max_cross = 128;
    Event e3 = makeEvent(par, 8, m, ofb, 1.0, 999);
    const double e1 = jacError(par, 8, e3, m, ofb, 1.0e-8);
    check(e1 < 1.0e-4, "with a 2 T solenoid, median relative disagreement",
          e1, 1.0e-4);
  }

  // The chi2 surface has deep false minima along the direction that scales the
  // momenta and the tension together, so a single start only converges from
  // close by. Global convergence is the multistart's job and is check 5.
  std::printf("\n4. a fit started inside the basin returns to the answer\n");
  {
    Event e2 = makeEvent(par, 8, m, of, 1.0, 2024);
    double seed[7];
    for (int i = 0; i < 6; ++i) seed[i] = par[i]*1.01;   // 1 per cent out
    seed[6] = par[6] + 0.03;                             // and 0.03 dex
    LmResult r = annealFit(seed, 7, e2, m, FULL_SCHEDULE, 8, of, 400);
    check(r.chi2ndof < 3.0, "chi2/ndof after the fit", r.chi2ndof, 3.0);
    check(std::fabs(r.x[6] - par[6]) < 0.05,
          "|log10 sigma recovered  -  truth|",
          std::fabs(r.x[6] - par[6]), 0.05);
  }

  std::printf("\n5. the self seeded scan finds it with no starting point\n");
  {
    Event e2 = makeEvent(par, 8, m, of, 1.0, 7);
    ScanConfig cfg; cfg.n_sigma = 8; cfg.coarse_h = 2.0; cfg.fine_h = 1.0;
    ScanResult r = scanFit(e2, 100.0e3, 7, cfg, of);
    check(r.ok && r.chi2ndof < 3.0, "chi2/ndof of the scan",
          r.ok ? r.chi2ndof : 1.0e30, 3.0);
    // the scan works in units of m0, so the tension comes back scaled
    const double want = par[6] + std::log10(100.0e3/m);
    check(r.ok && std::fabs(r.x[6] - want) < 0.10,
          "|log10 sigma recovered  -  truth|",
          r.ok ? std::fabs(r.x[6] - want) : 1.0e30, 0.10);

    // The principal axes of the space points: the drift axis is the pair
    // direction and the plane normal is perpendicular to it.
    const Eigen::Vector3d ptot(par[0] + par[3], par[1] + par[4], par[2] + par[5]);
    const Eigen::Vector3d b(r.geo.bhat[0], r.geo.bhat[1], r.geo.bhat[2]);
    const Eigen::Vector3d nrm(r.geo.nplane[0], r.geo.nplane[1], r.geo.nplane[2]);
    const double ang = std::acos(std::min(1.0, b.dot(ptot.normalized())))*180.0/M_PI;
    check(r.geo.ok && ang < 2.0, "angle of the drift axis to the pair, deg",
          ang, 2.0);
    check(std::fabs(nrm.dot(ptot.normalized())) < 0.03,
          "|plane normal . pair direction|", std::fabs(nrm.dot(ptot.normalized())), 0.03);
    check(r.geo.rms[0] >= r.geo.rms[1] && r.geo.rms[1] >= r.geo.rms[2] &&
          r.geo.rms[2] < 0.05*r.geo.rms[0],
          "off plane RMS over the drift RMS", r.geo.rms[2]/r.geo.rms[0], 0.05);
  }

  std::printf("\n6. the result does not depend on the mass the fit is given\n");
  {
    Event e2 = makeEvent(par, 8, m, of, 1.0, 7);
    ScanConfig cfg; cfg.n_sigma = 8; cfg.coarse_h = 2.0; cfg.fine_h = 1.0;
    const ScanResult ref = scanFit(e2, 100.0e3, 7, cfg, of);
    for (double m0 : {50.0e3, 300.0e3}) {
      const ScanResult r = scanFit(e2, m0, 7, cfg, of);
      const double dsm = std::fabs((r.x[6] - std::log10(m0))
                                   - (ref.x[6] - std::log10(100.0e3)));
      const double dchi = std::fabs(r.chi2ndof - ref.chi2ndof)
                          /std::max(ref.chi2ndof, 1.0);
      char lbl[96];
      std::snprintf(lbl, sizeof lbl, "m0 = %3.0f GeV: |d log10(sigma/m)|", m0/1.0e3);
      check(r.ok && ref.ok && dsm < 0.02, lbl, dsm, 0.02);
      std::snprintf(lbl, sizeof lbl, "m0 = %3.0f GeV: relative change of chi2/ndof", m0/1.0e3);
      check(r.ok && ref.ok && dchi < 0.05, lbl, dchi, 0.05);
    }
  }

  std::printf("\n%s  (%d failure%s)\n", failures ? "FAILED" : "all checks pass",
              failures, failures == 1 ? "" : "s");
  return failures ? 1 : 0;
}
