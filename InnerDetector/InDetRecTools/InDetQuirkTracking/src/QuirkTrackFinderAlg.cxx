/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
#include "InDetQuirkTracking/QuirkTrackFinderAlg.h"

#include "xAODTracking/TrackParticleAuxContainer.h"

namespace InDet {

  StatusCode QuirkTrackFinderAlg::initialize() {
    ATH_CHECK(m_selector.retrieve());
    ATH_CHECK(m_finder.retrieve());
    ATH_CHECK(m_hardScatter.retrieve());
    ATH_CHECK(m_outKey.initialize());
    ATH_MSG_INFO("Writing quirk tracks to '" << m_outKey.key() << "'");
    return StatusCode::SUCCESS;
  }

  StatusCode QuirkTrackFinderAlg::execute(const EventContext& ctx) const {

    SG::WriteHandle<xAOD::TrackParticleContainer> out(m_outKey, ctx);
    ATH_CHECK(out.record(std::make_unique<xAOD::TrackParticleContainer>(),
                         std::make_unique<xAOD::TrackParticleAuxContainer>()));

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
                                          vertex, c.pdgId1, c.pdgId2,
                                          *out, result));
      if (!result.converged) {
        ATH_MSG_DEBUG("Fit did not converge for a candidate with "
                      << c.spacePoints1.size() << " + "
                      << c.spacePoints2.size() << " space points");
        continue;
      }
      ATH_MSG_DEBUG("Quirk pair: pT " << result.p1.perp()/1000. << " / "
                    << result.p2.perp()/1000. << " GeV, chi2/ndof "
                    << result.chi2 << "/" << result.ndof);
    }
    return StatusCode::SUCCESS;
  }

}  // namespace InDet
