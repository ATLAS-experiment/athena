/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "InDetQuirkTracking/QuirkScanFitTool.h"

#include "GaudiKernel/PhysicalConstants.h"
#include "QuirkScan.h"

#include <chrono>
#include <cmath>

namespace {

  /// Map one space point onto the fit's hit record.
  InDet::QuirkFit::Hit toHit(const InDet::QuirkSpacePoint& sp, double minSigmaMm) {
    InDet::QuirkFit::Hit h;
    h.pos = sp.position;
    h.endcap = sp.isEndcap;
    h.sig_rphi = std::max(std::sqrt(std::max(sp.varR, 0.)), minSigmaMm);
    // The second coordinate is z on a barrel cylinder and r on an endcap disc.
    // On a strip it lies along the strip, where the position comes from
    // assuming a track from the beamspot. A quirk does not come from the
    // beamspot, so the uncertainty there is the half strip length.
    h.sig_long = std::max(std::sqrt(std::max(sp.varZ, 0.)), minSigmaMm);
    if (sp.isStrip && sp.halfStripLength > 0.)
      h.sig_long = std::max(h.sig_long, sp.halfStripLength);
    return h;
  }

}  // namespace

namespace InDet {

  StatusCode QuirkScanFitTool::findQuirkTracks(
      const std::vector<QuirkSpacePoint>& sp1,
      const std::vector<QuirkSpacePoint>& sp2,
      const Amg::Vector3D& vertexMm,
      QuirkFitResult& result) const {

    result = QuirkFitResult{};

    if (sp1.size() < m_minHits || sp2.size() < m_minHits) {
      ATH_MSG_DEBUG("Only " << sp1.size() << " + " << sp2.size()
                    << " space points, need " << m_minHits
                    << " on each quirk; no fit attempted");
      return StatusCode::SUCCESS;
    }

    QuirkFit::Event ev;
    for (const auto& s : sp1) ev.hits1.push_back(toHit(s, m_minSigmaMm));
    for (const auto& s : sp2) ev.hits2.push_back(toHit(s, m_minSigmaMm));
    ev.vertex = vertexMm;

    QuirkFit::ScanConfig cfg;
    cfg.log_sigma_over_m_lo = m_logSigmaOverMassLo;
    cfg.log_sigma_over_m_hi = m_logSigmaOverMassHi;
    cfg.n_sigma = m_nSigma;
    cfg.gb_list = m_gbList.value();
    cfg.phi_list = m_phiList.value();
    cfg.n_keep = m_nKeep;
    cfg.max_nfev = m_maxNfev;
    cfg.max_nfev_fine = m_maxNfevFine;
    cfg.coarse_step = m_coarseStepMm;
    cfg.fine_step = m_fineStepMm;

    QuirkFit::FitOpts opts;
    opts.r_reach = m_rMaxMm;
    opts.z_reach = m_zMaxMm;
    opts.step = m_fineStepMm;
    opts.sig_normal = m_normalSigmaMm;

    // The mass is held fixed. The hits measure Lambda^2/m and p/m, so the
    // trajectory and its chi2 do not depend on the value given here, while the
    // momenta and Lambda scale with it.
    const double m0 = m_massGeV*Gaudi::Units::GeV;

    const auto t0 = std::chrono::steady_clock::now();
    const QuirkFit::ScanResult r = QuirkFit::scanFit(ev, m0, cfg, opts);
    const double seconds = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - t0).count();

    if (!r.ok) {
      ATH_MSG_DEBUG("Scan fit did not return a usable result");
      return StatusCode::SUCCESS;
    }

    // r.x is (p1, p2, log10 sigma) with momenta in GeV.
    result.converged = true;
    result.p1 = r.x.head<3>()*Gaudi::Units::GeV;
    result.p2 = r.x.segment<3>(3)*Gaudi::Units::GeV;
    result.chi2 = r.chi2;
    result.ndof = r.ndof;
    result.logSigma = r.x[6];
    result.massGeV = m_massGeV;
    result.nStartingPoints = r.n_start;
    result.driftAxis = r.geo.drift;
    result.planeNormal = r.geo.normal;
    result.amplitudeMm = r.geo.a_perp;
    for (int i = 0; i < 3; ++i) result.rmsMm[i] = r.geo.rms[i];

    // Split the chi2 between the two quirks. The residual vector holds
    // RES_PER_HIT entries per hit, quirk one first.
    Eigen::VectorXd res(ev.nres());
    if (QuirkFit::evaluate(r.x, ev, m0, 1.0, opts, res.data(), nullptr)) {
      const Eigen::Index n1 = QuirkFit::RES_PER_HIT*sp1.size();
      result.chi2Quirk1 = res.head(n1).squaredNorm();
      result.chi2Quirk2 = res.tail(res.size() - n1).squaredNorm();
    }

    result.meanResidualMm = QuirkFit::meanDistance(r.x, ev, m0, opts);

    // sigma = Lambda^2 / hbar c
    result.lambdaEv = std::sqrt(std::pow(10., r.x[6])*Gaudi::Units::hbarc)
                      /Gaudi::Units::eV;

    ATH_MSG_DEBUG("Quirk scan fit: chi2/ndof " << r.chi2ndof
                  << " from " << r.n_start << " starting points, "
                  << sp1.size() << "+" << sp2.size() << " space points, "
                  << seconds << " s. Lambda = " << result.lambdaEv
                  << " eV at m = " << result.massGeV << " GeV");
    return StatusCode::SUCCESS;
  }

}  // namespace InDet
