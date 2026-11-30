/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef DiMuMon_H
#define DiMuMon_H



#include "AthenaMonitoring/AthenaMonManager.h"
#include "AthenaMonitoring/ManagedMonitorToolBase.h"
#include "xAODTracking/TrackParticle.h"
#include "xAODTracking/TrackParticleContainer.h"
#include "xAODMuon/MuonContainer.h"
#include <vector>
#include <map>

class TH1F;
class TH2F;


class DiMuMon : public ManagedMonitorToolBase
{
 public:

  using ManagedMonitorToolBase::ManagedMonitorToolBase;

  virtual ~DiMuMon();

  virtual StatusCode initialize();
  virtual StatusCode bookHistograms();
  virtual StatusCode fillHistograms(const EventContext& ctx);
  virtual StatusCode procHistograms();


  template <class T> void RegisterHisto(MonGroup& mon, T* histo);
  double getInvmass(const xAOD::TrackParticle* track1, const xAOD::TrackParticle* track2, double Mass) const;
  double getCrtDiff(const xAOD::TrackParticle* id1, const xAOD::TrackParticle* id2 ) const;
  double getEta(const xAOD::TrackParticle* id1, const xAOD::TrackParticle* id2 ) const;
  double getPhi(const xAOD::TrackParticle* id1, const xAOD::TrackParticle* id2 ) const;
  double getPt(const xAOD::TrackParticle* id1, const xAOD::TrackParticle* id2 ) const;
  void iterativeGausFit(TH2F* hin, const std::vector<TH1F*>& hout, int mode);
  bool trackQuality(const xAOD::TrackParticle *idTrk);


 protected:

  int m_lumiBlockNum{};

  IntegerProperty m_nMassBins{this, "nMassBins", 60};
  IntegerProperty m_nVarBins{this, "nVarBins", 10};
  IntegerProperty m_nPtBins{this, "nPtBins", 100};
  IntegerProperty m_nEtaBins{this, "nEtaBins", 32};
  IntegerProperty m_nPhiBins{this, "nPhiBins", 36};

  double m_coneSize{};
  double m_isolationCut{};
  DoubleProperty m_minInvmass{this, "minInvmass", 60.};
  DoubleProperty m_maxInvmass{this, "maxInvmass", 120.};
  DoubleProperty m_ptCut{this, "ptCut", 0.}; //GeV
  DoubleProperty m_etaCut{this, "etaCut", 2.5};

  StringProperty m_resonName{this, "resonName", "Zmumu"};
  StringProperty m_triggerChainName{this, "triggerChainName", "NoTrig"};
  SG::ReadHandleKey<xAOD::MuonContainer> m_muonCollection{this, "muonCollection", "Muons"};

  BooleanProperty m_doFits{this, "doFits", false};
  BooleanProperty m_doSaveFits{this, "doSaveFits", false};
  BooleanProperty m_setDebug{this, "setDebug", false};


  StringArrayProperty m_regions{this, "regions", {}};
  StringArrayProperty m_varsVSmean{this, "varsVSmean", {}};
  StringArrayProperty m_varsVSwidth{this, "varsVSwidth", {}};
  StringArrayProperty m_varsDistr{this, "varsDistr", {}};
  std::map< std::string, std::pair <double, double> > m_varRanges;
  std::map< std::string, double > m_varValues;
  std::map< std::string, std::string > m_varLabels;

  TH1F* m_chi2{};
  TH1F* m_stat{};
  std::map< std::string, TH1F*, std::less<> > m_invmass;
  std::map< std::string, std::map< std::string, TH2F*> > m_2DinvmassVSx;
  std::map< std::string, std::map< std::string, TH1F*> > m_invmassVSx;
  std::map< std::string, std::map< std::string, TH1F*> > m_widthVSx;
  std::map< std::string, std::map< std::string, TH1F*> > m_xDistr;

};

#endif
