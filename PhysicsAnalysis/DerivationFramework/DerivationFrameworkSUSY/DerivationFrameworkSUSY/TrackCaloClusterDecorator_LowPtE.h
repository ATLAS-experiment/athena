/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


#ifndef DERIVATIONFRAMEWORK_TRACKCALOCLUSTERDECORATOR_LOWPTE_H
#define DERIVATIONFRAMEWORK_TRACKCALOCLUSTERDECORATOR_LOWPTE_H


#include "AthenaBaseComps/AthAlgTool.h"
#include "DerivationFrameworkInterfaces/IAugmentationTool.h"
#include "xAODTracking/TrackParticleContainer.h"
#include "xAODCaloEvent/CaloClusterContainer.h"
#include "Gaudi/Property.h"
#include "StoreGate/WriteDecorHandleKey.h"
#include <string>

namespace DerivationFramework {

  class TrackCaloClusterDecorator_LowPtE : public extends<AthAlgTool, IAugmentationTool> {
  public:
    using base_class::base_class;
    virtual StatusCode initialize() override;
    virtual StatusCode addBranches(const EventContext& ctx) const override final;

  private:
    SG::ReadHandleKey<xAOD::TrackParticleContainer> m_trackKey{this, "ContainerName", "", "Input TrackParticle container"};
    SG::ReadHandleKey<xAOD::CaloClusterContainer> m_caloClusterKey{this, "CaloClusterContainerName", "CaloCalTopoClusters", "Input CaloCluster container"};
    
    Gaudi::Property<std::string> m_containerName{this, "ContainerName", "", "Input TrackParticle container name"};
    Gaudi::Property<double> m_upperPtLimit{this, "UpperPtLimit", 5.0, "upper limit to track pT in GeV"};
    Gaudi::Property<double> m_lowerPtLimit{this, "LowerPtLimit", 0.5, "lower limit to track pT in GeV"};
    // variables for track-calo position matching
    Gaudi::Property<double> m_dEtaCut{this, "dEtaCut", 0.1, "Cut on |dEta| between track and calo cluster"};
    Gaudi::Property<double> m_cosdPhiCut{this, "cosdPhiCut", 0.8, "Lower cut on cos(dPhi)"};
    // Thresholds for sin(dPhi)_ext.
    // dPhi is phi difference between calo cluster and track at IP.
    // sin(dPhi)_ext corrects sin(dPhi) by taking into effects of magnetic curvature for barrel and endcap separately
    // barrel(|eta|<1.5)  : sin(dPhi)_ext = sin(dPhi) + 0.45*trackCharge/trackPt[GeV]
    // endcap (|eta|=>1.5): sin(dPhi)_ext = sin(dPhi) + 2/(exp(1.13*|eta|)-exp(-1.13*|eta|)) * trackCharge/trackPt[GeV]
    Gaudi::Property<double> m_sindPhiCut{this, "sindPhiCut", 0.2, "Upper cut on |sin(dPhi)_ext|"};
    Gaudi::Property<std::string> m_prefix{this, "Prefix", "", "Prefix for decoration names"};
  
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_caloclusEtaKey{this, "CaloClusEtaKey", m_trackKey, "SUSY20_trackCaloClusEta_ele"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_caloclusPhiKey{this, "CaloClusPhiKey", m_trackKey, "SUSY20_trackCaloClusPhi_ele"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_caloclusEKey{this, "CaloClusEKey", m_trackKey, "SUSY20_trackCaloClusE_ele"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_caloclusMKey{this, "CaloClusMKey", m_trackKey, "SUSY20_trackCaloClusM_ele"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_sampleEKey{this, "SampleEKey", m_trackKey, "SUSY20_trackCaloSampleE_ele"};
    SG::WriteDecorHandleKey<xAOD::TrackParticleContainer> m_sampleNumberKey{this, "SampleNumberKey", m_trackKey, "SUSY20_trackCaloSampleNumber_ele"};
  };
}

#endif //DERIVATIONFRAMEWORK_TRACKCALOCLUSTERDECORATOR_LOWPTE_H
