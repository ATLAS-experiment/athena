/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


#ifndef DERIVATIONFRAMEWORK_TRACKASSOCIATEDCALOSAMPLEDECORATOR_LOWPTMU_H
#define DERIVATIONFRAMEWORK_TRACKASSOCIATEDCALOSAMPLEDECORATOR_LOWPTMU_H


#include "AthenaBaseComps/AthAlgTool.h"
#include "DerivationFrameworkInterfaces/IAugmentationTool.h"
#include "xAODTracking/TrackParticleContainer.h"
#include "xAODCaloEvent/CaloClusterContainer.h"
#include "Gaudi/Property.h"
#include "StoreGate/WriteDecorHandleKey.h"
#include <string>

namespace DerivationFramework {

  class TrackAssociatedCaloSampleDecorator_LowPtMu : public extends<AthAlgTool, IAugmentationTool> {
  public:
    using base_class::base_class;
    virtual StatusCode initialize() override;
    virtual StatusCode addBranches(const EventContext& ctx) const override final;

  private:
    SG::ReadHandleKey<xAOD::TrackParticleContainer> m_trackKey{this, "ContainerName", "", "Input TrackParticle container"};
    SG::ReadHandleKey<xAOD::CaloClusterContainer> m_caloClusterKey{this, "CaloClusterContainerName", "CaloCalTopoClusters", "Input CaloCluster container"};
    Gaudi::Property<double> m_upperPtLimit{this, "UpperPtLimit", 5.0, "upper limit to track pT in GeV"};
    Gaudi::Property<double> m_lowerPtLimit{this, "LowerPtLimit", 1.0, "lower limit to track pT in GeV"};

    // variables for track-calo position matching
    Gaudi::Property<double> m_dEtaCut{this, "dEtaCut", 0.15, "Cut on |dEta| between track and calo cluster"};
    Gaudi::Property<double> m_cosdPhiCut{this, "cosdPhiCut", 0.6, "Lower cut on cos(dPhi)"};
     /**  Thresholds for dSin(dPhi).
         dPhi is phi diffarence between calo cluster and track at IP.
         dSin(dPhi) is sin(dPhi) diffarence between sin(dphi) calculated from actual dPhi and estimated by a function with pT 
         estimated sin(dPhi) = -0.5/pT (positive charge): 0.5/pT (negative charge) 
         dSin(dPhi) distribution is not symmetric. So, two thresholds are set.
    */
    Gaudi::Property<double> m_sindPhiLongTailCut{this, "sindPhiLongTailCut", 0.25, "Cut on sin(dPhi) on the long-tail side"};
    Gaudi::Property<double> m_sindPhiShortTailCut{this, "sindPhiShortTailCut", 0.15, "Cut on sin(dPhi) on the short-tail side"};

    Gaudi::Property<std::string> m_prefix{this, "Prefix", "", "Prefix for decoration names"};

    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_caloclusEtaKey{this, "CaloClusEtaKey", m_trackKey, "SUSY20_trackCaloClusEta"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_caloclusPhiKey{this, "CaloClusPhiKey", m_trackKey, "SUSY20_trackCaloClusPhi"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_sampleEKey{this, "SampleEKey", m_trackKey, "SUSY20_trackCaloSampleE"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_sampleNumberKey{this, "SampleNumberKey", m_trackKey, "SUSY20_trackCaloSampleNumber"};

  };
}

#endif //DERIVATIONFRAMEWORK_TRACKASSOCIATEDCALOSAMPLEDECORATOR_LOWPTMU_H

