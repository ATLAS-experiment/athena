/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "InDetQuirkTracking/QuirkScanFitTool.h"


#include "QuirkScan.h"

#include <chrono>
#include <cmath>

namespace {

  /// Map one space point onto the fit's hit record. varR and varZ are the
  /// transverse and longitudinal variances the fit expects.
  InDet::QuirkFit::Hit toHit(const InDet::QuirkSpacePoint& sp,
                             double minSigmaMm, double stripInflateMm) {
    InDet::QuirkFit::Hit h;
    h.x = sp.position.x();
    h.y = sp.position.y();
    h.z = sp.position.z();
    h.rlay = std::hypot(h.x, h.y);
    h.endcap = sp.isEndcap;
    h.sig_rphi = std::max(std::sqrt(std::max(sp.varR, 0.)), minSigmaMm);

    // The second coordinate is z on a barrel cylinder and r on an endcap disc.
    // Both are along the strip, where the position comes from assuming a track
    // from the beamspot. A quirk does not come from the beamspot, so the
    // uncertainty there is the half strip length.
    double sl = std::max(std::sqrt(std::max(sp.varZ, 0.)), minSigmaMm);
    if (sp.isStrip && sp.halfStripLength > 0.) {
      sl = std::max(sl, sp.halfStripLength);
    }
    if (sp.isStrip && stripInflateMm > 0.) {
      sl = std::hypot(sl, stripInflateMm);
    }
    h.sig_long = sl;
    return h;
  }

}  // namespace

namespace InDet {

  StatusCode QuirkScanFitTool::initialize() {
    if (m_bz == 0.) {
      ATH_MSG_ERROR("SolenoidTesla is zero. The mass is then degenerate with "
                    "the momenta and the tension.");
      return StatusCode::FAILURE;
    }
    return StatusCode::SUCCESS;
  }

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

    InDet::QuirkFit::Event ev;
    ev.hits1.reserve(sp1.size());
    ev.hits2.reserve(sp2.size());
    for (const auto& s : sp1)
      ev.hits1.push_back(toHit(s, m_minSigmaMm, m_stripSigmaInflate));
    for (const auto& s : sp2)
      ev.hits2.push_back(toHit(s, m_minSigmaMm, m_stripSigmaInflate));
    ev.vertex = vertexMm;
    InDet::QuirkFit::buildIndex(ev);

    InDet::QuirkFit::ScanConfig cfg;
    cfg.log_sigma_over_m_lo = m_logSigmaOverMassLo;
    cfg.log_sigma_over_m_hi = m_logSigmaOverMassHi;
    cfg.n_sigma = m_nSigma;
    cfg.n_sigma_escalate = m_nSigmaEscalate;
    cfg.escalate_chi2 = m_escalateChi2;
    cfg.gb_list.assign(m_gbList.value().begin(), m_gbList.value().end());
    cfg.phi_list.assign(m_phiList.value().begin(), m_phiList.value().end());
    cfg.n_keep = m_nKeep;
    cfg.max_nfev = m_maxNfev;
    cfg.max_nfev_fine = m_maxNfevFine;
    cfg.coarse_h = m_coarseBracketMm;
    cfg.fine_h = m_fineBracketMm;
    if (m_bz != 0.) {
      cfg.coarse_dt_field = m_coarseDtField;
      cfg.fine_dt_field = m_fineDtField;
      if (m_coarseFieldFree) cfg.coarse_bz = 0.;
    }

    InDet::QuirkFit::FitOpts opts;
    opts.r_reach = m_rMaxMm;
    opts.z_reach = m_zMaxMm;
    opts.bz = m_bz;
    opts.dt_field = m_fineDtField;

    // The mass is held fixed. The hits measure Lambda^2/m and p/m, so the
    // trajectory and its chi2 do not depend on the value given here, while the
    // momenta and Lambda scale with it.
    constexpr int NPAR = 7;
    const double m0MeV = m_massGeV * 1.0e3;

    const auto t0 = std::chrono::steady_clock::now();
    const InDet::QuirkFit::ScanResult r = InDet::QuirkFit::scanFit(ev, m0MeV, NPAR, cfg, opts);
    const double seconds = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - t0).count();

    if (!r.ok) {
      ATH_MSG_DEBUG("Scan fit did not return a usable result");
      return StatusCode::SUCCESS;
    }

    // par is (p1[3], p2[3], log10 sigma) with momenta in GeV; the
    // EDM wants MeV.
    result.converged = true;
    result.p1 = Amg::Vector3D(r.x[0] * 1.0e3, r.x[1] * 1.0e3, r.x[2] * 1.0e3);
    result.p2 = Amg::Vector3D(r.x[3] * 1.0e3, r.x[4] * 1.0e3, r.x[5] * 1.0e3);
    result.chi2 = r.chi2;
    result.ndof = r.ndof;
    result.logSigma = r.x[6];
    result.massGeV = m_massGeV;
    result.nStartingPoints = r.n_start;
    result.driftAxis = Amg::Vector3D(r.geo.bhat[0], r.geo.bhat[1], r.geo.bhat[2]);
    result.planeNormal =
        Amg::Vector3D(r.geo.nplane[0], r.geo.nplane[1], r.geo.nplane[2]);
    result.amplitudeMm = r.geo.a_perp;
    for (int i = 0; i < 3; ++i) result.rmsMm[i] = r.geo.rms[i];

    // Split the chi2 between the two quirks. The residual vector holds two
    // entries per hit, quirk one first.
    std::vector<double> res(ev.nres(), 0.);
    if (QuirkFit::evaluate(r.x, NPAR, ev, m0MeV, 1.0, opts, res.data(), nullptr)) {
      const std::size_t n1 = 2*sp1.size();
      double c1 = 0., c2 = 0.;
      for (std::size_t k = 0; k < res.size(); ++k) {
        (k < n1 ? c1 : c2) += res[k]*res[k];
      }
      result.chi2Quirk1 = c1;
      result.chi2Quirk2 = c2;
    }

    // sigma = Lambda^2 / hbar c, with sqrt(sigma hbar c) in MeV.
    const double sigmaMeVmm = std::pow(10., r.x[6]);
    result.lambdaEv =
        std::sqrt(sigmaMeVmm * QuirkFit::HBARC_MEV_MM) * 1.0e6;

    ATH_MSG_DEBUG("Quirk scan fit: chi2/ndof " << r.chi2ndof
                  << " from " << r.n_start << " starting points, "
                  << sp1.size() << "+" << sp2.size() << " space points, "
                  << seconds << " s. Lambda = " << result.lambdaEv
                  << " eV, m = " << result.massGeV << " GeV");
    return StatusCode::SUCCESS;
  }

}  // namespace InDet
