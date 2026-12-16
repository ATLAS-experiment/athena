/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/// @author Jackson Carl Burzynski <jackson.carl.burzynski@cern.ch>
#include "DerivationFrameworkLLP/QuirkTruthCandidateSelector.h"

#include "AthContainers/ConstAccessor.h"
#include "TruthUtils/MagicNumbers.h"

#include <algorithm>

namespace DerivationFramework {

  StatusCode QuirkTruthCandidateSelector::initialize() {
    ATH_CHECK(m_spKeys.initialize());
    ATH_CHECK(m_truthKey.initialize());
    ATH_CHECK(detStore()->retrieve(m_pixelId, "PixelID"));
    ATH_CHECK(detStore()->retrieve(m_sctId, "SCT_ID"));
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

    // index of the quirk the IDs belong to, or -1
    auto owner = [&](const std::vector<int>& ids) {
      for (int i = 0; i < 2; ++i)
        for (int id : ids)
          if (std::find(quirkIds[i].begin(), quirkIds[i].end(), id)
              != quirkIds[i].end()) return i;
      return -1;
    };
    const SG::ConstAccessor<std::vector<int>> accIds(m_truthIdDecor);

    std::size_t nSeen = 0;
    for (const auto& key : m_spKeys) {
      SG::ReadHandle<xAOD::SpacePointContainer> sps(key, ctx);
      if (!sps.isValid()) {
        ATH_MSG_WARNING("Space point container '" << key.key()
                        << "' not found; skipping it");
        continue;
      }
      const bool haveTruthLink =
          !sps->empty() && accIds.isAvailable(*sps->front());
      if (!haveTruthLink) {
        ATH_MSG_WARNING("'" << key.key() << "' has no '" << m_truthIdDecor
                        << "' decoration; skipping this container");
        continue;
      }

      for (const xAOD::SpacePoint* sp : *sps) {
        ++nSeen;
        const auto gp = sp->globalPosition();
        const Amg::Vector3D pos(gp(0, 0), gp(1, 0), gp(2, 0));

        const int which = owner(accIds(*sp));
        if (which < 0) continue;

        InDet::QuirkSpacePoint qsp;
        qsp.position = pos;
        qsp.isStrip = (sp->elementIdList().size() > 1);
        const double sigmaRPhi = qsp.isStrip ? m_stripSigmaRPhi : m_pixelSigmaRPhi;
        qsp.varR = sigmaRPhi * sigmaRPhi;
        // along a strip the fit uses the half strip length
        if (!qsp.isStrip) qsp.varZ = m_pixelSigmaLong * m_pixelSigmaLong;
        if (!sp->elementIdList().empty()) {
          const IdentifierHash hash = sp->elementIdList().front();
          qsp.isEndcap = qsp.isStrip
              ? (m_sctId->barrel_ec(m_sctId->wafer_id(hash)) != 0)
              : (m_pixelId->barrel_ec(m_pixelId->wafer_id(hash)) != 0);
        }
        if (qsp.isStrip) qsp.halfStripLength = sp->topHalfStripLength();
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
