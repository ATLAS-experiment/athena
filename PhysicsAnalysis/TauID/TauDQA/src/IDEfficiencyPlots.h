/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef TAUDQA_IDEFFICIENCYPLOTS_H
#define TAUDQA_IDEFFICIENCYPLOTS_H

#include "TrkValHistUtils/PlotBase.h"
#include "xAODTau/TauJet.h"

class TProfile;

namespace Tau{

class IDEfficiencyPlots: public PlotBase {
public:
  IDEfficiencyPlots(PlotBase *pParent, const std::string& sDir, std::string sTauJetContainerName);
  virtual ~IDEfficiencyPlots() = default;
  
  void fill(const xAOD::TauJet& tau, float weight, float avg_mu);

  TProfile* m_eff_pt_jetGNTauloose{};
  TProfile* m_eff_pt_jetGNTaumed{};
  TProfile* m_eff_pt_jetGNTautight{};

  TProfile* m_eff_pt_jetGNTaulooseHighPt{};
  TProfile* m_eff_pt_jetGNTaumedHighPt{};
  TProfile* m_eff_pt_jetGNTautightHighPt{};

  TProfile* m_eff_mu_jetGNTauloose{};
  TProfile* m_eff_mu_jetGNTaumed{};
  TProfile* m_eff_mu_jetGNTautight{};

  TProfile* m_eff_highmu_jetGNTauloose{};
  TProfile* m_eff_highmu_jetGNTaumed{};
  TProfile* m_eff_highmu_jetGNTautight{};

  TProfile* m_eff_jetGNTauloose{};
  TProfile* m_eff_jetGNTaumed{};
  TProfile* m_eff_jetGNTautight{};

  TProfile* m_eff_pt_eVetoloose{};
  TProfile* m_eff_pt_eVetomed{};
  TProfile* m_eff_pt_eVetotight{};

  TProfile* m_eff_pt_eVetolooseHighPt{};
  TProfile* m_eff_pt_eVetomedHighPt{};
  TProfile* m_eff_pt_eVetotightHighPt{};

  TProfile* m_eff_eta_eVetoloose{};
  TProfile* m_eff_higheta_eVetoloose{};
  TProfile* m_eff_eta_eVetomed{};
  TProfile* m_eff_higheta_eVetomed{};
  TProfile* m_eff_eta_eVetotight{};
  TProfile* m_eff_higheta_eVetotight{};

  TProfile* m_eff_eVetoloose{};
  TProfile* m_eff_eVetomed{};
  TProfile* m_eff_eVetotight{};

  
private:
  void initializePlots();
  std::string m_sTauJetContainerName;
};
  
}

#endif
