/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
// Levenberg-Marquardt for a small dense problem, with a robust loss and
// Marquardt's diagonal scaling. Seven or eight parameters, so the normal
// equations are an 8x8 Cholesky decomposition.
#ifndef INDETQUIRKTRACKING_QUIRKSOLVER_H
#define INDETQUIRKTRACKING_QUIRKSOLVER_H

#include <cmath>
#include <vector>
#include "QuirkModel.h"

namespace InDet::QuirkFit {

enum class Loss { Linear, SoftL1 };

struct LmResult {
  double x[NPMAX]{};
  double chi2{0.0};
  int ndof{1};
  double chi2ndof{0.0};
  int nfev{0};
  int status{0};         // 1 ftol, 2 xtol, 3 gtol, 0 budget, -1 failure
  bool ok{false};
};

namespace detail {

// Scaling of the residual and Jacobian for a robust loss, following
// scipy.optimize, so the Gauss-Newton step of the scaled problem is the step
// of the robust cost.
inline double applyLoss(Loss loss, double f_scale, int n, int np,
                        std::vector<double>& r, std::vector<double>& J) {
  if (loss == Loss::Linear) {
    double c = 0.0;
    for (int i = 0; i < n; ++i) c += r[i]*r[i];
    return 0.5*c;
  }
  const double fs2 = f_scale*f_scale;
  double cost = 0.0;
  for (int i = 0; i < n; ++i) {
    const double z = r[i]*r[i]/fs2;
    const double s = std::sqrt(1.0 + z);
    const double rho0 = 2.0*(s - 1.0);
    const double rho1 = 1.0/s;
    const double rho2 = -0.5/((1.0 + z)*s);
    cost += fs2*rho0;
    double js = rho1 + 2.0*rho2*r[i]*r[i]/fs2;
    if (js < 1.0e-300) js = 1.0e-300;
    js = std::sqrt(js);
    const double fw = r[i]*rho1/js;
    for (int k = 0; k < np; ++k) J[i*np + k] *= js;
    r[i] = fw;
  }
  return 0.5*cost;
}

inline double lossCost(Loss loss, double f_scale, int n,
                       const std::vector<double>& r) {
  double c = 0.0;
  if (loss == Loss::Linear) {
    for (int i = 0; i < n; ++i) c += r[i]*r[i];
    return 0.5*c;
  }
  const double fs2 = f_scale*f_scale;
  for (int i = 0; i < n; ++i)
    c += fs2*2.0*(std::sqrt(1.0 + r[i]*r[i]/fs2) - 1.0);
  return 0.5*c;
}

inline bool cholSolve(double* A, double* b, int n) {
  for (int i = 0; i < n; ++i) {
    for (int j = 0; j <= i; ++j) {
      double s = A[i*n + j];
      for (int k = 0; k < j; ++k) s -= A[i*n + k]*A[j*n + k];
      if (i == j) {
        if (s <= 0.0) return false;
        A[i*n + j] = std::sqrt(s);
      } else {
        A[i*n + j] = s/A[j*n + j];
      }
    }
  }
  for (int i = 0; i < n; ++i) {
    double s = b[i];
    for (int k = 0; k < i; ++k) s -= A[i*n + k]*b[k];
    b[i] = s/A[i*n + i];
  }
  for (int i = n - 1; i >= 0; --i) {
    double s = b[i];
    for (int k = i + 1; k < n; ++k) s -= A[k*n + i]*b[k];
    b[i] = s/A[i*n + i];
  }
  return true;
}

}  // namespace detail

inline LmResult lmFit(const double* seed, int np, const Event& ev, double m0,
                      double scale, const FitOpts& o, int max_nfev,
                      Loss loss = Loss::Linear, double f_scale = 3.0) {
  using namespace detail;
  LmResult R;
  const int n = ev.nres();
  R.ndof = std::max(n - np, 1);
  for (int i = 0; i < np; ++i) R.x[i] = seed[i];
  if (n <= 0) return R;

  std::vector<double> r(n), J(std::size_t(n)*np), rt(n), g(np), diag(np, 0.0);
  std::vector<double> A(std::size_t(np)*np), step(np), xt(np);

  bool good = evaluate(R.x, np, ev, m0, scale, o, r.data(), J.data());
  R.nfev = 1;
  double cost = applyLoss(loss, f_scale, n, np, r, J);
  if (!good) cost = lossCost(loss, f_scale, n, r);

  double lambda = 1.0e-3;
  for (int iter = 0; iter < 500 && R.nfev < max_nfev; ++iter) {
    for (int a = 0; a < np; ++a) {
      g[a] = 0.0;
      for (int b = 0; b <= a; ++b) {
        double s = 0.0;
        for (int i = 0; i < n; ++i) s += J[std::size_t(i)*np + a]*J[std::size_t(i)*np + b];
        A[a*np + b] = s; A[b*np + a] = s;
      }
      for (int i = 0; i < n; ++i) g[a] += J[std::size_t(i)*np + a]*r[i];
    }
    double gmax = 0.0;
    for (int a = 0; a < np; ++a) gmax = std::max(gmax, std::fabs(g[a]));
    if (gmax < 1.0e-12) { R.status = 3; break; }
    // Marquardt scaling, equivalent to scipy's x_scale="jac".
    for (int a = 0; a < np; ++a)
      diag[a] = std::max(diag[a], std::max(A[a*np + a], 1.0e-12));

    bool stepped = false;
    for (int trial = 0; trial < 30 && R.nfev < max_nfev; ++trial) {
      std::vector<double> Ad(A);
      for (int a = 0; a < np; ++a) Ad[a*np + a] += lambda*diag[a];
      for (int a = 0; a < np; ++a) step[a] = -g[a];
      if (!cholSolve(Ad.data(), step.data(), np)) { lambda *= 10.0; continue; }
      double snorm = 0.0, xnorm = 0.0;
      for (int a = 0; a < np; ++a) {
        xt[a] = R.x[a] + step[a];
        snorm += step[a]*step[a];
        xnorm += R.x[a]*R.x[a];
      }
      good = evaluate(xt.data(), np, ev, m0, scale, o, rt.data(), nullptr);
      ++R.nfev;
      const double ctry = lossCost(loss, f_scale, n, rt);
      if (std::isfinite(ctry) && ctry < cost) {
        const double drop = (cost - ctry)/std::max(cost, 1.0e-300);
        for (int a = 0; a < np; ++a) R.x[a] = xt[a];
        cost = ctry;
        lambda = std::max(lambda/5.0, 1.0e-12);
        stepped = true;
        if (std::sqrt(snorm) < 1.0e-12*(std::sqrt(xnorm) + 1.0e-12)) R.status = 2;
        else if (drop < 1.0e-12) R.status = 1;
        break;
      }
      lambda *= 5.0;
      if (lambda > 1.0e14) break;
    }
    if (!stepped) { if (R.status == 0) R.status = 2; break; }
    if (R.status != 0) break;
    if (R.nfev >= max_nfev) break;
    evaluate(R.x, np, ev, m0, scale, o, r.data(), J.data());
    ++R.nfev;
    applyLoss(loss, f_scale, n, np, r, J);
  }

  evaluate(R.x, np, ev, m0, scale, o, r.data(), nullptr);
  double c2 = 0.0;
  for (int i = 0; i < n; ++i) c2 += r[i]*r[i];
  R.chi2 = c2;
  R.chi2ndof = c2/R.ndof;
  R.ok = std::isfinite(c2);
  return R;
}

// Annealing schedule: inflate every resolution, minimise, shrink. At the
// coarsest scale the basin of attraction covers an order one error in the
// momenta, which is what lets a coarse grid of starts converge.
inline LmResult annealFit(const double* seed, int np, const Event& ev,
                          double m0, const double* sched, int nsched,
                          const FitOpts& o, int max_nfev) {
  LmResult R;
  double x[NPMAX];
  for (int i = 0; i < np; ++i) x[i] = seed[i];
  int nfev = 0;
  for (int s = 0; s < nsched; ++s) {
    const Loss lo = (sched[s] <= 1.0) ? Loss::Linear : Loss::SoftL1;
    R = lmFit(x, np, ev, m0, sched[s], o, max_nfev, lo, 3.0);
    for (int i = 0; i < np; ++i) x[i] = R.x[i];
    nfev += R.nfev;
  }
  for (int i = 0; i < np; ++i) R.x[i] = x[i];
  const int n = ev.nres();
  std::vector<double> r(n);
  evaluate(x, np, ev, m0, 1.0, o, r.data(), nullptr);
  double c2 = 0.0;
  for (int i = 0; i < n; ++i) c2 += r[i]*r[i];
  R.ndof = std::max(n - np, 1);
  R.chi2 = c2; R.chi2ndof = c2/R.ndof; R.nfev = nfev;
  R.ok = std::isfinite(c2);
  return R;
}

}  // namespace InDet::QuirkFit
#endif
