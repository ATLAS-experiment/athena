/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


/*  Decorates the InDetTrackParticles Container with calorimeter  */
/*  sample information.   */

/*  Author: Kaito Sugizaki (kaito.sugizaki@cern.ch)   */
/*  modified for Rel25: Risako Tagami (risako.tagami@cern.ch)  */

#include "DerivationFrameworkSUSY/TrackCaloClusterDecorator_LowPtE.h"

#include "StoreGate/ReadHandle.h"
#include "FourMomUtils/P4Helpers.h"
#include "StoreGate/WriteDecorHandle.h"

#include <vector>
#include <cmath>

namespace DerivationFramework {

  StatusCode TrackCaloClusterDecorator_LowPtE::initialize() {
    ATH_CHECK(m_trackKey.initialize());
    ATH_CHECK(m_caloClusterKey.initialize());
    ATH_CHECK(m_caloclusEtaKey.initialize());
    ATH_CHECK(m_caloclusPhiKey.initialize());
    ATH_CHECK(m_caloclusEKey.initialize());
    ATH_CHECK(m_caloclusMKey.initialize());
    ATH_CHECK(m_sampleEKey.initialize());
    ATH_CHECK(m_sampleNumberKey.initialize());
    return StatusCode::SUCCESS;
  }


  StatusCode TrackCaloClusterDecorator_LowPtE::addBranches(const EventContext& ctx) const  {

    SG::WriteDecorHandle<xAOD::TrackParticleContainer, std::vector<float>> dec_caloclusEta(m_caloclusEtaKey, ctx);
    SG::WriteDecorHandle<xAOD::TrackParticleContainer, std::vector<float>> dec_caloclusPhi(m_caloclusPhiKey, ctx);
    SG::WriteDecorHandle<xAOD::TrackParticleContainer, std::vector<float>> dec_caloclusE(m_caloclusEKey, ctx);
    SG::WriteDecorHandle<xAOD::TrackParticleContainer, std::vector<float>> dec_caloclusM(m_caloclusMKey, ctx);
    SG::WriteDecorHandle<xAOD::TrackParticleContainer, std::vector<std::vector<float>>> dec_sampleE(m_sampleEKey, ctx);
    SG::WriteDecorHandle<xAOD::TrackParticleContainer, std::vector<std::vector<int>>> dec_sampleNumber(m_sampleNumberKey, ctx);

    SG::ReadHandle<xAOD::TrackParticleContainer> tracks(m_trackKey, ctx);
    if (!tracks.isValid()) {
      ATH_MSG_ERROR("could not retrieve TrackParticleContainer " << m_trackKey.key());
      return StatusCode::FAILURE;
    }

    SG::ReadHandle<xAOD::CaloClusterContainer> caloClusters(m_caloClusterKey, ctx);
    if (!caloClusters.isValid()) {
      ATH_MSG_ERROR("could not retrieve CaloClusterContainer " << m_caloClusterKey.key());
      return StatusCode::FAILURE;
    }

    // Find calo clusters associated to each track
    for (const xAOD::TrackParticle* trk : *tracks) {
      std::vector<float> caloClusEta;
      std::vector<float> caloClusPhi;
      std::vector<float> caloClusE;
      std::vector<float> caloClusM;
      std::vector< std::vector<float> > vec_sampleE;
      std::vector< std::vector<int> > vec_sampleNumber;

      dec_caloclusEta(*trk) = caloClusEta;
      dec_caloclusPhi(*trk) = caloClusPhi;
      dec_caloclusE(*trk) = caloClusE;
      dec_caloclusM(*trk) = caloClusM;
      dec_sampleE(*trk) = vec_sampleE;
      dec_sampleNumber(*trk) = vec_sampleNumber;

      const double trkPt = trk->pt() * 0.001; // [GeV]
      const double trkCharge = trk->charge();
      if (trkPt > m_upperPtLimit || trkPt < m_lowerPtLimit) continue;

      for (const xAOD::CaloCluster* clus : *caloClusters) {
        std::vector<float> sampleE;
        std::vector<int> sampleNumber;

        const double dEta = clus->eta() - trk->eta();
        const double dPhi = P4Helpers::deltaPhi(clus->phi(), trk->phi());
        const double abs_trkEta = std::abs(trk->eta());

        // Extrapolate the phi direction.
        const double cosdPhi = std::cos(dPhi);
        const double sindPhi = std::sin(dPhi);
        const double sindPhi_ext = abs_trkEta < 1.5 ?
          sindPhi + 0.45 * trkCharge / trkPt :
          sindPhi + 2.0 / (std::exp(1.13 * abs_trkEta) - std::exp(-1.13 * abs_trkEta)) * trkCharge / trkPt;

        const bool dPhiMatched = (std::abs(sindPhi_ext) < m_sindPhiCut) && (cosdPhi > m_cosdPhiCut);
        if (std::abs(dEta) > m_dEtaCut || !dPhiMatched) continue;

        // no calo cluster cuts in DAOD (20220708)
        caloClusEta.push_back(clus->eta());
        caloClusPhi.push_back(clus->phi());
        caloClusE.push_back(clus->e());
        caloClusM.push_back(clus->m());
        for (int iSample = CaloSampling::PreSamplerB; iSample < CaloSampling::Unknown; ++iSample) {
          const CaloSampling::CaloSample sampling = static_cast<CaloSampling::CaloSample>(iSample);
          if (clus->hasSampling(sampling)) {
            sampleE.push_back(clus->eSample(sampling));
            sampleNumber.push_back(iSample);
          }
        }

        vec_sampleE.push_back(sampleE);
        vec_sampleNumber.push_back(sampleNumber);
      }

      dec_sampleE(*trk) = std::move(vec_sampleE);
      dec_sampleNumber(*trk) = std::move(vec_sampleNumber);
      dec_caloclusEta(*trk) = std::move(caloClusEta);
      dec_caloclusPhi(*trk) = std::move(caloClusPhi);
      dec_caloclusE(*trk) = std::move(caloClusE);
      dec_caloclusM(*trk) = std::move(caloClusM);
    }

    return StatusCode::SUCCESS;
  }

}
