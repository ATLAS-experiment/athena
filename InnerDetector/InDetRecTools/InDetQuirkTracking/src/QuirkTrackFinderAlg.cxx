/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
#include "InDetQuirkTracking/QuirkTrackFinderAlg.h"

#include "StoreGate/WriteDecorHandle.h"
#include "xAODTracking/TrackParticleAuxContainer.h"

namespace InDet {

  StatusCode QuirkTrackFinderAlg::initialize() {
    ATH_CHECK(m_selector.retrieve());
    ATH_CHECK(m_finder.retrieve());
    ATH_CHECK(m_outKey.initialize());
    ATH_CHECK(m_decLambda.initialize());
    ATH_CHECK(m_decMass.initialize());
    ATH_CHECK(m_decLogSigma.initialize());
    ATH_CHECK(m_decChi2.initialize());
    ATH_CHECK(m_decNdof.initialize());
    ATH_CHECK(m_decChi2Own.initialize());
    ATH_CHECK(m_decNsp.initialize());
    ATH_CHECK(m_decNstart.initialize());
    ATH_CHECK(m_decPartner.initialize());
    ATH_CHECK(m_decDriftPhi.initialize());
    ATH_CHECK(m_decDriftEta.initialize());
    ATH_CHECK(m_decNormalX.initialize());
    ATH_CHECK(m_decNormalY.initialize());
    ATH_CHECK(m_decNormalZ.initialize());
    ATH_CHECK(m_decAmplitude.initialize());
    ATH_CHECK(m_decRmsDrift.initialize());
    ATH_CHECK(m_decRmsTransverse.initialize());
    ATH_CHECK(m_decRmsNormal.initialize());
    return StatusCode::SUCCESS;
  }

  StatusCode QuirkTrackFinderAlg::execute(const EventContext& ctx) const {

    SG::WriteHandle<xAOD::TrackParticleContainer> out(m_outKey, ctx);
    ATH_CHECK(out.record(std::make_unique<xAOD::TrackParticleContainer>(),
                         std::make_unique<xAOD::TrackParticleAuxContainer>()));

    SG::WriteDecorHandle<xAOD::TrackParticleContainer, float>
        decLambda(m_decLambda, ctx), decMass(m_decMass, ctx),
        decLogSigma(m_decLogSigma, ctx), decChi2(m_decChi2, ctx),
        decChi2Own(m_decChi2Own, ctx),
        decDriftPhi(m_decDriftPhi, ctx), decDriftEta(m_decDriftEta, ctx),
        decNormalX(m_decNormalX, ctx), decNormalY(m_decNormalY, ctx),
        decNormalZ(m_decNormalZ, ctx), decAmplitude(m_decAmplitude, ctx),
        decRmsDrift(m_decRmsDrift, ctx), decRmsTransverse(m_decRmsTransverse, ctx),
        decRmsNormal(m_decRmsNormal, ctx);
    SG::WriteDecorHandle<xAOD::TrackParticleContainer, int>
        decNdof(m_decNdof, ctx), decNsp(m_decNsp, ctx),
        decNstart(m_decNstart, ctx), decPartner(m_decPartner, ctx);

    std::vector<QuirkCandidate> candidates;
    ATH_CHECK(m_selector->candidates(ctx, candidates));
    if (candidates.empty()) {
      ATH_MSG_DEBUG("No quirk pair candidate in this event");
      return StatusCode::SUCCESS;
    }

    const xAOD::Vertex* pv = m_hardScatter->getHardScatter();
    if (!pv) {
      ATH_MSG_WARNING("No hard scatter vertex; no quirk tracks written");
      return StatusCode::SUCCESS;
    }
    const Amg::Vector3D vertex(pv->x(), pv->y(), pv->z());

    for (const QuirkCandidate& c : candidates) {
      QuirkFitResult result;
      ATH_CHECK(m_finder->findQuirkTracks(c.spacePoints1, c.spacePoints2,
                                          vertex, result));
      if (!result.converged) {
        ATH_MSG_DEBUG("Fit did not converge for a candidate with "
                      << c.spacePoints1.size() << " + "
                      << c.spacePoints2.size() << " space points");
        continue;
      }

      const std::size_t first = out->size();
      for (int i = 0; i < 2; ++i) {
        const Amg::Vector3D& p = (i == 0) ? result.p1 : result.p2;
        const int pdgId = (i == 0) ? c.pdgId1 : c.pdgId2;
        const double q = (pdgId > 0) ? 1. : -1.;
        const double mag = p.mag();

        xAOD::TrackParticle* tp = new xAOD::TrackParticle();
        out->push_back(tp);
        // The perigee is with respect to the production vertex, so d0 and z0
        // are zero by construction. The trajectory is not a helix, so these
        // parameters carry the direction and the momentum only.
        tp->setDefiningParameters(0., 0., p.phi(), p.theta(),
                                  (mag > 0.) ? q/mag : 0.);
        tp->setFitQuality(result.chi2, result.ndof);

        decLambda(*tp) = result.lambdaEv;
        decMass(*tp) = result.massGeV;
        decLogSigma(*tp) = result.logSigma;
        decChi2(*tp) = result.chi2;
        decNdof(*tp) = result.ndof;
        decChi2Own(*tp) =
            (i == 0) ? result.chi2Quirk1 : result.chi2Quirk2;
        decNsp(*tp) = int((i == 0) ? c.spacePoints1.size()
                                   : c.spacePoints2.size());
        decNstart(*tp) = int(result.nStartingPoints);
        decDriftPhi(*tp) = result.driftAxis.phi();
        decDriftEta(*tp) = result.driftAxis.eta();
        decNormalX(*tp) = result.planeNormal.x();
        decNormalY(*tp) = result.planeNormal.y();
        decNormalZ(*tp) = result.planeNormal.z();
        decAmplitude(*tp) = result.amplitudeMm;
        decRmsDrift(*tp) = result.rmsMm[0];
        decRmsTransverse(*tp) = result.rmsMm[1];
        decRmsNormal(*tp) = result.rmsMm[2];
      }
      decPartner(*(*out)[first]) = int(first + 1);
      decPartner(*(*out)[first + 1]) = int(first);

      ATH_MSG_DEBUG("Quirk pair: pT " << result.p1.perp()/1000. << " / "
                    << result.p2.perp()/1000. << " GeV, chi2/ndof "
                    << result.chi2 << "/" << result.ndof
                    << ", Lambda " << result.lambdaEv << " eV, m "
                    << result.massGeV << " GeV");
    }
    return StatusCode::SUCCESS;
  }

}  // namespace InDet
