/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


/*  Decorates the InDetTrackParticles Container with calorimeter  */
/*  sample information. 						  */

/*  Author: Hiroaki Hibi (hiroaki.hibi@cern.ch)   */	
/*  modified for Rel25: Risako Tagami (risako.tagami@cern.ch)  */

#include "DerivationFrameworkSUSY/TrackAssociatedCaloSampleDecorator_LowPtMu.h"

#include "StoreGate/ReadHandle.h"
#include "FourMomUtils/P4Helpers.h"
#include "StoreGate/WriteDecorHandle.h"

#include <vector>
#include <cmath>

namespace DerivationFramework {

  StatusCode TrackAssociatedCaloSampleDecorator_LowPtMu::initialize() {

    ATH_CHECK(m_trackKey.initialize());
    ATH_CHECK(m_caloClusterKey.initialize());
    ATH_CHECK(m_caloclusEtaKey.initialize());
    ATH_CHECK(m_caloclusPhiKey.initialize());
    ATH_CHECK(m_sampleEKey.initialize());
    ATH_CHECK(m_sampleNumberKey.initialize());
    return StatusCode::SUCCESS;
  }


  StatusCode TrackAssociatedCaloSampleDecorator_LowPtMu::addBranches(const EventContext& ctx) const  {

    SG::WriteDecorHandle<xAOD::TrackParticleContainer, std::vector<float>> dec_caloclusEta(m_caloclusEtaKey, ctx);
    SG::WriteDecorHandle<xAOD::TrackParticleContainer, std::vector<float>> dec_caloclusPhi(m_caloclusPhiKey, ctx);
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

    // save caloclusters associated InDetTrackParticles
    for (const xAOD::TrackParticle* trk : *tracks) {
      std::vector<float> caloClusEta;
      std::vector<float> caloClusPhi;
      std::vector< std::vector<float> > vec_sampleE;
      std::vector< std::vector<int> > vec_sampleNumber;

      dec_caloclusEta(*trk) = caloClusEta;
      dec_caloclusPhi(*trk) = caloClusPhi;
      dec_sampleE(*trk) = vec_sampleE;
      dec_sampleNumber(*trk) = vec_sampleNumber;

      const double trkPt = trk->pt() * 0.001; // [GeV]
      if (trkPt > m_upperPtLimit || trkPt < m_lowerPtLimit) continue;

      for (const xAOD::CaloCluster* clus : *caloClusters) {
        std::vector<float> sampleE;
        std::vector<int> sampleNumber;

        const double dEta = clus->eta() - trk->eta();
        const double dPhi = P4Helpers::deltaPhi(clus->phi(), trk->phi());

        // Extrapolate the phi direction.
        // sin(dPhi) should be +/- 0.5/TrackPt, where dPhi is the phi difference between calo cluster and track at IP.
        const double dSinPhi = trk->charge() == 1 ? std::sin(dPhi) + 0.5 * (1.0 / trkPt) : std::sin(dPhi) - 0.5 * (1.0 / trkPt);
        const double cosdPhi = std::cos(dPhi);

        const bool dPHImatching = trk->charge() == 1 ?
          -m_sindPhiShortTailCut < dSinPhi && dSinPhi < m_sindPhiLongTailCut :
          -m_sindPhiLongTailCut < dSinPhi && dSinPhi < m_sindPhiShortTailCut;
        if (std::abs(dEta) > m_dEtaCut || !dPHImatching || cosdPhi < m_cosdPhiCut) continue;

        caloClusEta.push_back(clus->eta());
        caloClusPhi.push_back(clus->phi());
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
    }

    return StatusCode::SUCCESS;
  }

}
