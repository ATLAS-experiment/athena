/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
// Levenberg-Marquardt for the seven parameter fit, with an optional robust
// loss and Marquardt's diagonal scaling.
#ifndef INDETQUIRKTRACKING_QUIRKSOLVER_H
#define INDETQUIRKTRACKING_QUIRKSOLVER_H

#include <algorithm>
#include <array>
#include <cmath>
#include <Eigen/Cholesky>
#include "QuirkResiduals.h"

namespace InDet::QuirkFit {

enum class Loss { Linear, SoftL1 };

struct LmResult {
  Par x{Par::Zero()};
  double chi2{0.0}, chi2ndof{0.0};
  int ndof{1};
  bool ok{false};
};

namespace detail {

using Jacobian = Eigen::Matrix<double, Eigen::Dynamic, NP, Eigen::RowMajor>;

// The soft L1 loss rho(z) = 2 (sqrt(1 + z) - 1), z = (r/f)^2, applied to the
// residuals and Jacobian as in scipy.optimize, so that the Gauss-Newton step
// of the scaled problem is the step of the robust cost. Returns the cost.
inline double applyLoss(Loss loss, double f, Eigen::VectorXd& r, Jacobian& J) {
  if (loss == Loss::Linear) return 0.5*r.squaredNorm();
  double cost = 0.0;
  for (Eigen::Index i = 0; i < r.size(); ++i) {
    const double z = r[i]*r[i]/(f*f);
    const double s = std::sqrt(1.0 + z);
    const double rho1 = 1.0/s, rho2 = -0.5/((1.0 + z)*s);
    cost += f*f*2.0*(s - 1.0);
    const double js = std::sqrt(std::max(rho1 + 2.0*rho2*z, 1.0e-300));
    J.row(i) *= js;
    r[i] *= rho1/js;
  }
  return 0.5*cost;
}

inline double lossCost(Loss loss, double f, const Eigen::VectorXd& r) {
  if (loss == Loss::Linear) return 0.5*r.squaredNorm();
  return f*f*((1.0 + r.array().square()/(f*f)).sqrt() - 1.0).sum();
}

inline double chi2At(const Par& x, const Event& ev, double m0, const FitOpts& o) {
  Eigen::VectorXd r(ev.nres());
  evaluate(x, ev, m0, 1.0, o, r.data(), nullptr);
  return r.squaredNorm();
}

}  // namespace detail

// Minimise at a fixed scale of every hit resolution.
inline LmResult lmFit(const Par& seed, const Event& ev, double m0, double scale,
                      const FitOpts& o, int max_nfev, Loss loss, double f_scale) {
  using namespace detail;
  using Mat = Eigen::Matrix<double, NP, NP>;
  LmResult R;
  R.x = seed;
  const int n = ev.nres();
  R.ndof = std::max(n - NP, 1);
  if (n <= 0) return R;

  Eigen::VectorXd r(n), rt(n);
  Jacobian J(n, NP);
  const bool good = evaluate(R.x, ev, m0, scale, o, r.data(), J.data());
  int nfev = 1;
  double cost = applyLoss(loss, f_scale, r, J);
  if (!good) cost = lossCost(loss, f_scale, r);

  double lambda = 1.0e-3;
  Par diag = Par::Zero();
  // The gradient goes as one over the hit variance, so it is tested against its
  // own value at the start rather than a fixed number.
  double gref = 0.0;
  while (nfev < max_nfev) {
    const Mat A = J.transpose()*J;
    const Par g = J.transpose()*r;
    const double gmax = g.cwiseAbs().maxCoeff();
    if (gref <= 0.0) gref = gmax;
    if (gmax < 1.0e-12*std::max(gref, 1.0e-300)) break;
    diag = diag.cwiseMax(A.diagonal().cwiseMax(1.0e-12));

    bool stepped = false, converged = false;
    for (int trial = 0; trial < 30 && nfev < max_nfev; ++trial) {
      Mat Ad = A;
      Ad.diagonal() += lambda*diag;
      const Eigen::LDLT<Mat> ldlt(Ad);
      if (ldlt.info() != Eigen::Success || !ldlt.isPositive()) {
        lambda *= 10.0;
        continue;
      }
      const Par step = ldlt.solve(-g);
      const Par xt = R.x + step;
      evaluate(xt, ev, m0, scale, o, rt.data(), nullptr);
      ++nfev;
      const double ctry = lossCost(loss, f_scale, rt);
      if (std::isfinite(ctry) && ctry < cost) {
        converged = step.norm() < 1.0e-12*(R.x.norm() + 1.0e-12) ||
                    (cost - ctry)/std::max(cost, 1.0e-300) < 1.0e-12;
        R.x = xt;
        cost = ctry;
        lambda = std::max(lambda/5.0, 1.0e-12);
        stepped = true;
        break;
      }
      lambda *= 5.0;
      if (lambda > 1.0e14) break;
    }
    if (!stepped || converged || nfev >= max_nfev) break;
    evaluate(R.x, ev, m0, scale, o, r.data(), J.data());
    ++nfev;
    applyLoss(loss, f_scale, r, J);
  }

  R.chi2 = chi2At(R.x, ev, m0, o);
  R.chi2ndof = R.chi2/R.ndof;
  R.ok = std::isfinite(R.chi2);
  return R;
}

// Annealing: inflate every resolution, minimise, shrink. At the coarsest scale
// the basin of attraction covers an order one error in the momenta, which is
// what lets a coarse grid of starts converge. The robust loss is used until
// the resolutions are back to their true values.
template <std::size_t N>
inline LmResult annealFit(const Par& seed, const Event& ev, double m0,
                          const std::array<double, N>& schedule,
                          const FitOpts& o, int max_nfev) {
  LmResult R;
  R.x = seed;
  for (double s : schedule)
    R = lmFit(R.x, ev, m0, s, o, max_nfev,
              (s <= 1.0) ? Loss::Linear : Loss::SoftL1, 3.0);
  return R;
}

}  // namespace InDet::QuirkFit
#endif
