/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
#undef NDEBUG
#include "CxxUtils/checker_macros.h"
ATLAS_NO_CHECK_FILE_THREAD_SAFETY;
// Self contained checks for the quirk fit. No input files.
//
//   1. the residuals vanish on hits laid on the trajectory itself
//   2. the chi2 does not depend on the sampling step
//   3. the analytic Jacobian matches central differences
//   4. a fit started near a known answer returns to it
//   5. the self seeded scan finds it with no starting point, and the space
//      point geometry recovers the pair direction and plane
//   6. the result does not depend on the mass the fit is given
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include "QuirkScan.h"

using namespace InDet::QuirkFit;

namespace {

int failures = 0;

void check(bool ok, const char* what, double got) {
  std::printf("  %-58s %12.3e  %s\n", what, got, ok ? "ok" : "FAILED");
  if (!ok) ++failures;
}

// Barrel cylinders and endcap discs, roughly the inner detector layout.
struct Layer { double c; bool disc; double sig_rphi, sig_long; };
std::vector<Layer> detector() {
  std::vector<Layer> l;
  const double R[10] = {34, 70, 116, 172, 260, 360, 500, 660, 820, 1020};
  const double SRP[10] = {0.015, 0.015, 0.015, 0.015, 0.025, 0.025, 0.025,
                          0.025, 0.040, 0.040};
  const double SLG[10] = {0.08, 0.08, 0.08, 0.08, 0.8, 0.8, 0.8, 0.8, 20, 20};
  for (int i = 0; i < 10; ++i) l.push_back({R[i], false, SRP[i], SLG[i]});
  for (double z : {495.0, 580.0, 650.0, 750.0, 850.0, 1000.0}) {
    l.push_back({z, true, 0.030, 1.5});
    l.push_back({-z, true, 0.030, 1.5});
  }
  return l;
}

// The first crossing of each layer by one quirk, located by bisection on the
// closed form and smeared by smear times the layer resolution.
std::vector<Hit> layHits(const PairKin<double>& K, double s, double smear,
                         std::mt19937& rng) {
  std::normal_distribution<double> gauss(0.0, 1.0);
  const Eigen::Vector3d vtx = Eigen::Vector3d::Zero();
  const double tmax = timeToLeave(K, vtx, 1150.0, 3000.0, 60.0);
  const double dt = 0.5/(K.d.norm() + K.w.norm());
  auto pos = [&](double t) { return posAt(K, vtx, s, t, phaseOf(t, K)); };
  std::vector<Hit> hits;
  for (const Layer& L : detector()) {
    auto side = [&](double t) {
      const Eigen::Vector3d p = pos(t);
      return L.disc ? p.z() - L.c : p.head<2>().norm() - L.c;
    };
    double a = 0.0;
    const bool fa = side(a) < 0.0;
    for (double b = dt; b <= tmax; b += dt) {
      if ((side(b) < 0.0) == fa) { a = b; continue; }
      for (int it = 0; it < 60; ++it) {
        const double mid = 0.5*(a + b);
        ((side(mid) < 0.0) == fa ? a : b) = mid;
      }
      Eigen::Vector3d p = pos(0.5*(a + b));
      const double r = p.head<2>().norm();
      if (std::fabs(p.z()) > 1500.0 || (L.disc && (r < 120.0 || r > 1050.0))) break;
      const Eigen::Vector3d ephi(-p.y()/r, p.x()/r, 0.0);
      const Eigen::Vector3d elong = L.disc ? Eigen::Vector3d(p.x()/r, p.y()/r, 0.0)
                                           : Eigen::Vector3d::UnitZ();
      p += smear*(L.sig_rphi*gauss(rng)*ephi + L.sig_long*gauss(rng)*elong);
      hits.push_back(Hit{p, L.sig_rphi, L.sig_long, L.disc});
      break;
    }
  }
  return hits;
}

Event makeEvent(const Par& par, double m, double smear, unsigned seed) {
  std::mt19937 rng(seed);
  const PairKin<double> K = buildKin<double>(par.data(), m);
  Event ev;
  ev.hits1 = layHits(K, +1.0, smear, rng);
  ev.hits2 = layHits(K, -1.0, smear, rng);
  return ev;
}

double chi2ndof(const Par& par, const Event& ev, double m, const FitOpts& o) {
  Eigen::VectorXd r(ev.nres());
  evaluate(par, ev, m, 1.0, o, r.data(), nullptr);
  return r.squaredNorm()/std::max(ev.nres() - NP, 1);
}

// Median relative disagreement of the Jacobian with central differences,
// worst over the parameters.
double jacError(const Par& par, const Event& ev, double m, const FitOpts& o) {
  const int n = ev.nres();
  Eigen::VectorXd r(n), rp(n), rm(n);
  Eigen::Matrix<double, Eigen::Dynamic, NP, Eigen::RowMajor> J(n, NP);
  evaluate(par, ev, m, 1.0, o, r.data(), J.data());
  double worst = 0.0;
  for (int k = 0; k < NP; ++k) {
    const double h = 1.0e-6*std::max(1.0, std::fabs(par[k]));
    Par p = par;
    p[k] += h;
    evaluate(p, ev, m, 1.0, o, rp.data(), nullptr);
    p[k] = par[k] - h;
    evaluate(p, ev, m, 1.0, o, rm.data(), nullptr);
    std::vector<double> e(n);
    for (int i = 0; i < n; ++i) {
      const double fd = (rp[i] - rm[i])/(2.0*h);
      e[i] = std::fabs(J(i, k) - fd)/std::max(std::fabs(fd), 1.0);
    }
    std::nth_element(e.begin(), e.begin() + n/2, e.end());
    worst = std::max(worst, e[n/2]);
  }
  return worst;
}

// Uncertainty on log10 sigma from the Jacobian at a minimum, so that the
// recovered tension can be judged by its pull.
double sigmaLogSigma(const Par& par, const Event& ev, double m, const FitOpts& o) {
  const int n = ev.nres();
  Eigen::VectorXd r(n);
  Eigen::Matrix<double, Eigen::Dynamic, NP, Eigen::RowMajor> J(n, NP);
  evaluate(par, ev, m, 1.0, o, r.data(), J.data());
  const Eigen::Matrix<double, NP, NP> cov = (J.transpose()*J).inverse();
  return std::sqrt(cov(6, 6));
}

}  // namespace

int main() {
  // a definite, moderately boosted pair: 200 GeV quirks, 500 eV tension
  const double m = 200.0e3;
  const double sigma = 500.0*500.0*5.0677307e-3;   // Lambda^2 / hbar c
  Par par;
  {
    const double pstar = 120.0e3;
    const Eigen::Vector3d n(0.3015, 0.9045, 0.3015), be(0.5, 0.1, 0.35);
    const double b2 = be.squaredNorm();
    const double gam = 1.0/std::sqrt(1.0 - b2), k = (gam - 1.0)/b2;
    const double E = std::hypot(pstar, m);
    for (int q = 0; q < 2; ++q) {
      const Eigen::Vector3d pr = (q ? -pstar : pstar)*n;
      par.segment<3>(3*q) = (pr + (k*pr.dot(be) + gam*E)*be)/1000.0;
    }
    par[6] = std::log10(sigma);
  }
  std::printf("InDetQuirkTracking self test   sigma = %.4f MeV/mm\n\n", sigma);

  FitOpts of;
  of.step = 1.0;
  const Event exact = makeEvent(par, m, 0.0, 12345);
  const Event ev = makeEvent(par, m, 1.0, 999);
  std::printf("event: %d + %d hits\n", int(ev.hits1.size()), int(ev.hits2.size()));

  std::printf("\n1. the residuals vanish on hits laid on the trajectory\n");
  check(chi2ndof(par, exact, m, of) < 1.0e-12,
        "chi2/ndof of the true parameters on unsmeared hits",
        chi2ndof(par, exact, m, of));

  std::printf("\n2. the chi2 does not depend on the sampling step\n");
  {
    FitOpts fine = of;
    fine.step = 0.25;
    const double ca = chi2ndof(par, ev, m, of), cb = chi2ndof(par, ev, m, fine);
    check(std::fabs(ca - cb) < 1.0e-6*std::max(1.0, ca),
          "|chi2 at 1 mm  -  chi2 at 0.25 mm|", std::fabs(ca - cb));
  }

  std::printf("\n3. the analytic Jacobian matches central differences\n");
  {
    const double e0 = jacError(par, ev, m, of);
    check(e0 < 1.0e-6, "at the true parameters", e0);
    Par off = par;
    off.head<6>() *= 1.02;
    off[6] += 0.02;
    const double e1 = jacError(off, ev, m, of);
    check(e1 < 1.0e-6, "2 per cent away", e1);
  }

  // A single start only converges from close by. Global convergence is the
  // multistart's job and is check 5.
  std::printf("\n4. a fit started near the answer returns to it\n");
  {
    Par seed = par;
    seed.head<6>() *= 1.01;
    seed[6] += 0.03;
    const LmResult r = annealFit(seed, ev, m, FULL_SCHEDULE, of, 400);
    check(r.chi2ndof < 3.0, "chi2/ndof after the fit", r.chi2ndof);
    const double pull = (r.x[6] - par[6])/sigmaLogSigma(r.x, ev, m, of);
    check(std::fabs(pull) < 3.0, "pull of log10 sigma", pull);
  }

  std::printf("\n5. the self seeded scan finds it with no starting point\n");
  ScanConfig cfg;
  cfg.coarse_step = 2.0;
  cfg.fine_step = 1.0;
  const ScanResult ref = scanFit(ev, 100.0e3, cfg, of);
  {
    check(ref.ok && ref.chi2ndof < 3.0, "chi2/ndof of the scan",
          ref.ok ? ref.chi2ndof : 1.0e30);
    // the fit is given 100 GeV, so sigma comes back scaled by 100 GeV / m
    const double pull = (ref.x[6] - (par[6] + std::log10(100.0e3/m)))
                        /sigmaLogSigma(ref.x, ev, 100.0e3, of);
    check(ref.ok && std::fabs(pull) < 3.0, "pull of log10(sigma/m)", pull);

    const Eigen::Vector3d pair = (par.head<3>() + par.segment<3>(3)).normalized();
    const Geometry& G = ref.geo;
    const double ang = std::acos(std::min(1.0, G.drift.dot(pair)))*180.0/M_PI;
    check(G.ok && ang < 2.0, "angle of the SVD drift axis to the pair, deg", ang);
    check(std::fabs(G.normal.dot(pair)) < 0.03, "|SVD plane normal . pair direction|",
          std::fabs(G.normal.dot(pair)));
    check(G.rms[2] < 0.05*G.rms[0], "smallest over largest singular value",
          G.rms[2]/G.rms[0]);
  }

  std::printf("\n6. the result does not depend on the mass the fit is given\n");
  for (double m0 : {50.0e3, 300.0e3}) {
    const ScanResult r = scanFit(ev, m0, cfg, of);
    const double dsm = std::fabs((r.x[6] - std::log10(m0))
                                 - (ref.x[6] - std::log10(100.0e3)));
    const double dchi = std::fabs(r.chi2ndof - ref.chi2ndof)/std::max(ref.chi2ndof, 1.0);
    char lbl[96];
    std::snprintf(lbl, sizeof lbl, "m0 = %3.0f GeV: |d log10(sigma/m)|", m0/1.0e3);
    check(r.ok && ref.ok && dsm < 0.02, lbl, dsm);
    std::snprintf(lbl, sizeof lbl, "m0 = %3.0f GeV: relative change of chi2/ndof", m0/1.0e3);
    check(r.ok && ref.ok && dchi < 0.05, lbl, dchi);
  }

  std::printf("\n%s  (%d failure%s)\n", failures ? "FAILED" : "all checks pass",
              failures, failures == 1 ? "" : "s");
  return failures ? 1 : 0;
}
