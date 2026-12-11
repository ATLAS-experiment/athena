/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
#include "DerivationFrameworkLLP/QuirkTruthCandidateSelector.h"
#include "InDetQuirkTracking/QuirkTrajectory.h"

#include "xAODTruth/TruthVertex.h"
#include "AthContainers/ConstAccessor.h"
#include "TruthUtils/MagicNumbers.h"

#include <algorithm>
#include <cmath>

namespace DerivationFramework {

  StatusCode QuirkTruthCandidateSelector::initialize() {
    ATH_CHECK(m_spKeys.initialize());
    ATH_CHECK(m_truthKey.initialize());
    if (!m_finder.empty()) ATH_CHECK(m_finder.retrieve());
    return StatusCode::SUCCESS;
  }

  StatusCode QuirkTruthCandidateSelector::candidates(
      const EventContext& ctx,
      std::vector<InDet::QuirkCandidate>& out) const {

    SG::ReadHandle<xAOD::TruthParticleContainer> truth(m_truthKey, ctx);
    if (!truth.isValid()) {
      ATH_MSG_WARNING("No '" << m_truthKey.key() << "'; no candidate built");
      return StatusCode::SUCCESS;
    }

    const xAOD::TruthParticle* q[2] = {nullptr, nullptr};
    std::vector<int> quirkIds[2];
    for (const auto* p : *truth) {
      if (std::abs(p->pdgId()) != m_quirkPdgId) continue;
      const int idx = (p->pdgId() > 0) ? 0 : 1;
      quirkIds[idx].push_back(HepMC::uniqueID(p));
      if (p->status() == 1 && q[idx] == nullptr) q[idx] = p;
    }
    if (!q[0] || !q[1]) {
      ATH_MSG_DEBUG("Found " << ((q[0] ? 1 : 0) + (q[1] ? 1 : 0))
                    << " final state quirks, expected 2");
      return StatusCode::SUCCESS;
    }

    InDet::QuirkCandidate cand;
    cand.pdgId1 = q[0]->pdgId();
    cand.pdgId2 = q[1]->pdgId();
    const Amg::Vector3D p1(q[0]->px(), q[0]->py(), q[0]->pz());
    const Amg::Vector3D p2(q[1]->px(), q[1]->py(), q[1]->pz());

    // The proximity fallback needs a trajectory, which starts at the true
    // production vertex.
    Amg::Vector3D prodVtx(0., 0., 0.);
    if (q[0]->hasProdVtx()) {
      const auto* v = q[0]->prodVtx();
      prodVtx = Amg::Vector3D(v->x(), v->y(), v->z());
    }
    std::vector<Amg::Vector3D> path[2];
    bool havePath = false;
    if (!m_finder.empty()) {
      havePath = m_finder->sampleTrajectories(p1, p2, prodVtx, path[0],
                                              path[1]).isSuccess();
    }

    std::size_t nSeen = 0;
    for (const auto& key : m_spKeys) {
      SG::ReadHandle<xAOD::SpacePointContainer> sps(key, ctx);
      if (!sps.isValid()) {
        ATH_MSG_WARNING("Space point container '" << key.key()
                        << "' not found; skipping it");
        continue;
      }
      const SG::ConstAccessor<std::vector<int>> accIds(m_truthIdDecor);
      const bool haveTruthLink =
          !sps->empty() && accIds.isAvailable(*sps->front());
      if (!haveTruthLink && !(m_allowProximityFallback && havePath)) {
        ATH_MSG_WARNING("'" << key.key() << "' has no '" << m_truthIdDecor
                        << "' decoration and no proximity fallback is "
                        "available; skipping this container");
        continue;
      }

      for (const xAOD::SpacePoint* sp : *sps) {
        ++nSeen;
        const auto gp = sp->globalPosition();
        const Amg::Vector3D pos(gp(0, 0), gp(1, 0), gp(2, 0));

        int which = -1;
        if (haveTruthLink) {
          const std::vector<int>& ids = accIds(*sp);
          for (int i = 0; i < 2 && which < 0; ++i) {
            for (int id : ids) {
              if (std::find(quirkIds[i].begin(), quirkIds[i].end(), id)
                  != quirkIds[i].end()) { which = i; break; }
            }
          }
          if (which < 0) continue;
        } else {
          double d[2];
          for (int i = 0; i < 2; ++i)
            d[i] = InDet::QuirkFit::residualToPolyline(pos, path[i]).norm();
          which = (d[0] <= d[1]) ? 0 : 1;
          if (d[which] > m_maxAssignMm) continue;
        }

        InDet::QuirkSpacePoint qsp;
        qsp.position = pos;
        qsp.varR = sp->varianceR();
        qsp.varZ = sp->varianceZ();
        // Two detector elements indicate a strip space point.
        qsp.isStrip = (sp->elementIdList().size() > 1);
        if (qsp.isStrip) {
          qsp.halfStripLength = sp->topHalfStripLength();
          const auto sd = sp->topStripDirection();
          Amg::Vector3D dir(sd(0, 0), sd(1, 0), sd(2, 0));
          const double n = dir.norm();
          if (n > 0.) qsp.stripDirection = dir / n;
        }
        (which == 0 ? cand.spacePoints1 : cand.spacePoints2).push_back(qsp);
      }
    }

    ATH_MSG_DEBUG("Assigned " << cand.spacePoints1.size() << " + "
                  << cand.spacePoints2.size() << " of " << nSeen
                  << " space points");
    out.push_back(std::move(cand));
    return StatusCode::SUCCESS;
  }

}  // namespace DerivationFramework
