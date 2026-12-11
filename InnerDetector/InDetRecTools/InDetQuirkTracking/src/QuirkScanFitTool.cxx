/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "InDetQuirkTracking/QuirkScanFitTool.h"
#include "InDetQuirkTracking/QuirkTrajectory.h"

#include "xAODTracking/TrackParticle.h"
#include "xAODTracking/TrackParticleContainer.h"

#include "QuirkScan.h"

#include <chrono>
#include <cmath>

namespace {

  /// Map one space point onto the fit's hit record. varR and varZ are
  /// already the (r-phi, z) split the fit works in.
  InDet::QuirkFit::Hit toHit(const InDet::QuirkSpacePoint& sp,
                      double minSigmaMm, double stripInflateMm) {
    InDet::QuirkFit::Hit h;
    h.x = sp.position.x();
    h.y = sp.position.y();
    h.z = sp.position.z();
    h.rlay = std::hypot(h.x, h.y);
    h.sig_rphi = std::max(std::sqrt(std::max(sp.varR, 0.)), minSigmaMm);
    double sz = std::max(std::sqrt(std::max(sp.varZ, 0.)), minSigmaMm);
    if (sp.isStrip && stripInflateMm > 0.)
      sz = std::hypot(sz, stripInflateMm);
    h.sig_z = sz;
    return h;
  }

}  // namespace

namespace InDet {

  StatusCode QuirkScanFitTool::initialize() {
    ATH_MSG_INFO("Quirk scan fit: the space points and the vertex are the only "
                 "inputs. Momenta are seeded from an SVD of the hits and "
                 "log10(sigma) is scanned over ["
                 << m_logSigmaLo << ", " << m_logSigmaHi << "] in "
                 << m_nSigma << " rungs, so Lambda^2/m is fitted, not assumed.");
    ATH_MSG_INFO("The vertex is an input and is not fitted.");
    ATH_MSG_INFO("Unit mass " << m_massGeV << " GeV"
                 << (m_fitMass ? " (log10 m is a free parameter)"
                               : " (a choice of units with no field)"));
    if (m_bz != 0.) {
      ATH_MSG_INFO("Constant " << m_bz << " T for the final fit"
                   << (m_coarseFieldFree
                       ? ", with the multistart search on the closed form"
                       : ", including the multistart search"));
    } else {
      ATH_MSG_INFO("No field in the trajectory model. The closed form departs "
                   "from a 2 T trajectory by up to a few mm at Lambda below "
                   "500 eV, which is large against a pixel, so expect the chi2 "
                   "to be dominated by that rather than by the hit resolution.");
    }
    if (m_fitMass && m_bz == 0.) {
      ATH_MSG_ERROR("FitMass needs a field. With no field the trajectory "
                    "depends only on p/m and sigma/m, so the mass is not "
                    "measurable and the fit would be degenerate.");
      return StatusCode::FAILURE;
    }
    if (!m_fitMass && m_bz != 0.) {
      ATH_MSG_ERROR("SolenoidTesla is non-zero with FitMass false. The field "
                    "breaks the mass scaling, so QuirkMassGeV stops being a "
                    "unit and becomes an assumption about the real mass. "
                    "Either set FitMass true and let the eighth parameter "
                    "float, or set SolenoidTesla to zero, or set QuirkMassGeV "
                    "to the mass you mean and accept it as an input.");
      return StatusCode::FAILURE;
    }
    return StatusCode::SUCCESS;
  }

  StatusCode QuirkScanFitTool::findQuirkTracks(
      const std::vector<QuirkSpacePoint>& sp1,
      const std::vector<QuirkSpacePoint>& sp2,
      const Amg::Vector3D& vertexMm,
      int pdgId1, int pdgId2,
      xAOD::TrackParticleContainer& container,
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
    ev.vertex = {vertexMm.x(), vertexMm.y(), vertexMm.z()};
    InDet::QuirkFit::buildIndex(ev);

    InDet::QuirkFit::ScanConfig cfg;
    cfg.log_sigma_lo = m_logSigmaLo;
    cfg.log_sigma_hi = m_logSigmaHi;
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

    const double m0MeV = m_massGeV * 1.0e3;
    const int npar = m_fitMass ? 8 : 7;

    const auto t0 = std::chrono::steady_clock::now();
    const InDet::QuirkFit::ScanResult r = InDet::QuirkFit::scanFit(ev, m0MeV, npar, cfg, opts);
    const double seconds = std::chrono::duration<double>(
        std::chrono::steady_clock::now() - t0).count();

    if (!r.ok) {
      ATH_MSG_DEBUG("Scan fit did not return a usable result");
      return StatusCode::SUCCESS;
    }

    // par is (p1[3], p2[3], log10 sigma, [log10 m]), momenta in GeV at the
    // unit mass. The xAOD wants MeV.
    result.converged = true;
    result.p1 = Amg::Vector3D(r.x[0] * 1.0e3, r.x[1] * 1.0e3, r.x[2] * 1.0e3);
    result.p2 = Amg::Vector3D(r.x[3] * 1.0e3, r.x[4] * 1.0e3, r.x[5] * 1.0e3);
    result.chi2 = r.chi2;
    result.ndof = r.ndof;
    result.nIterations = r.n_start;
    result.status = 0;

    const double sigmaMeVmm = std::pow(10., r.x[6]);
    ATH_MSG_INFO("Quirk scan fit: chi2/ndof " << r.chi2ndof
                 << " from " << r.n_start << " starting points, "
                 << sp1.size() << "+" << sp2.size() << " space points, "
                 << seconds << " s. log10(sigma) = " << r.x[6]
                 << " i.e. Lambda = "
                 << std::sqrt(sigmaMeVmm * QuirkFit::HBARC_GEV_MM * 1.0e3) * 1.0e6
                 << " eV at m = " << m_massGeV << " GeV");

    for (int i = 0; i < 2; ++i) {
      const Amg::Vector3D& p = (i == 0) ? result.p1 : result.p2;
      auto* tp = new xAOD::TrackParticle();
      container.push_back(tp);
      const double pt = p.perp();
      const double q = ((i == 0) ? pdgId1 : pdgId2) > 0 ? 1. : -1.;
      tp->setDefiningParameters(0., 0., p.phi(), p.theta(),
                                (pt > 0.) ? q / p.mag() : 0.);
      tp->setFitQuality(result.chi2, result.ndof);
    }
    return StatusCode::SUCCESS;
  }

  StatusCode QuirkScanFitTool::sampleTrajectories(
      const Amg::Vector3D& p1MeV, const Amg::Vector3D& p2MeV,
      const Amg::Vector3D& vertexMm,
      std::vector<Amg::Vector3D>& path1,
      std::vector<Amg::Vector3D>& path2) const {
    // The tension is not known here, so the midpoint of the bracket is
    // used.
    const double lambdaEv =
        std::sqrt(std::pow(10., m_logSigmaLo + 0.5 * (m_logSigmaHi - m_logSigmaLo))
                  * QuirkFit::HBARC_GEV_MM * 1.0e3) * 1.0e6;
    if (!QuirkFit::traceThroughVolume(p1MeV * QuirkFit::MEV_TO_GEV,
                                      p2MeV * QuirkFit::MEV_TO_GEV,
                                      m_massGeV, lambdaEv, vertexMm,
                                      m_rMaxMm, m_zMaxMm, 1.0, 200000,
                                      path1, path2)) {
      return StatusCode::FAILURE;
    }
    return StatusCode::SUCCESS;
  }

}  // namespace InDet
