/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef IDPERFMON_ZMUMU_H
#define IDPERFMON_ZMUMU_H

//==============================================================================
// Include files...
//==============================================================================
#include "AthenaMonitoring/ManagedMonitorToolBase.h"
#include "InDetPerformanceMonitoring/ZmumuEvent.h"
#include "InDetPerformanceMonitoring/FourMuonEvent.h"
#include "InDetPerformanceMonitoring/EventAnalysis.h"
#include "InDetPerformanceMonitoring/MuonSelector.h"

#include "xAODTruth/TruthVertex.h"
#include "xAODTruth/TruthParticle.h"
#include "xAODTruth/TruthParticleContainer.h"
#include "ITrackToVertex/ITrackToVertex.h"

#include "GeneratorObjects/xAODTruthParticleLink.h"
#include "xAODTracking/TrackParticleContainer.h"
#include "xAODEgamma/Electron.h"
#include "xAODEgamma/ElectronContainer.h"
#include "xAODEgamma/EgammaTruthxAODHelpers.h"

#include "TrackVertexAssociationTool/TrackVertexAssociationTool.h"
#include "xAODEventInfo/EventInfo.h"

#include <map>
#include <string>
#include "TH1.h"
#include "TH2.h"

#include "AthenaBaseComps/AthAlgorithm.h"

#include "GaudiKernel/ToolHandle.h"
#include "GaudiKernel/ServiceHandle.h"
#include "TrkExInterfaces/IExtrapolator.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "BeamSpotConditionsData/BeamSpotData.h"

#include "TrigDecisionTool/TrigDecisionTool.h"
#include "TriggerMatchingTool/IMatchingTool.h" 
#include "egammaInterfaces/IegammaTrkRefitterTool.h"
#include "TrkVertexFitterInterfaces/ITrackToVertexIPEstimator.h"
#include "InDetTrackSelectionTool/IInDetTrackSelectionTool.h"
#include "MuonAnalysisInterfaces/IMuonSelectionTool.h"




namespace Trig{
  class TrigDecisionTool;
  class MatchingTool;
}

namespace TrigConf {
  class xAODConfigTool;
}

namespace CP { class ITrackVertexAssociationTool;}

class IDPerfMonZmumu : public AthAlgorithm
{
 public:
  // Constructors & destructors

  using AthAlgorithm::AthAlgorithm;

  ~IDPerfMonZmumu();

  // Overriden class functions.
  virtual StatusCode initialize();
  virtual StatusCode execute(const EventContext& ctx);
  virtual StatusCode finalize();

 protected:

 private:
  // Private class member functions.
  StatusCode          bookTrees ();
  StatusCode          CheckTriggerStatusAndPrescale ();
  void                Clear4MuNtupleVariables (); 
  void                ExtractIDHitsInformation(const xAOD::Muon* muon_pos, const xAOD::Muon* muon_neg);
  int                 GetMuonQualityValue(std::string qualityname);
  void                RegisterHistograms ();
  void                ResetCommonNtupleVectors ();
  const xAOD::Vertex* GetDiMuonVertex (const xAOD::TrackParticle*,const  xAOD::TrackParticle*);
  StatusCode          FillRecParameters       (const Trk::Track* track, const xAOD::TrackParticle* trackp_for_unbias, double charge,const xAOD::Vertex* vertex, const EventContext& ctx);
  StatusCode          FillRecParametersSimple (const Trk::Track* track, float charge, const xAOD::Vertex* vertex, const EventContext& ctx);
  StatusCode          FillRecParametersTP (const xAOD::TrackParticle* trackp, const xAOD::TrackParticle* trackp_for_unbias, double charge, const xAOD::Vertex* vertex, const EventContext& ctx);
  StatusCode          FillTruthParameters (const xAOD::TrackParticle* track, const EventContext& ctx);
  const xAOD::TruthParticle* getTruthParticle( const xAOD::IParticle& p );
  StatusCode          RunFourLeptonAnalysis ();

  // The Z0 tagger.
  ZmumuEvent     m_xZmm;
  FourMuonEvent  m_4mu;
  BooleanProperty m_UseTrigger{this, "UseTrigger", true};
  BooleanProperty m_doIsoSelection{this, "doIsoSelection", true};
  BooleanProperty m_doIPSelection{this, "doIPSelection", true};
  BooleanProperty m_doMCPSelection{this, "doMCPSelection", true};
  DoubleProperty m_MassWindowLow{this, "MassWindowLow", 60.0, "Lower cut in mu+mu- invariant mass"};
  DoubleProperty m_MassWindowHigh{this, "MassWindowHigh", 120.0, "Upper cut in mu+mu- invariant mass"};
  DoubleProperty m_LeadingMuonPtCut{this, "PtLeadingMuon", 20., "Pt cut on the leading muon"};
  DoubleProperty m_SecondMuonPtCut{this, "PtSecondMuon", 15., "Pt cut on the second muon"};
  DoubleProperty m_OpeningAngleCut{this, "OpeningAngle", 0.2, "Opening angle between the two muons (in radians)"};
  DoubleProperty m_Z0GapCut{this, "Z0Gap", 5.0, "maximum gap between the z0 of both muons (in mm)"};
  BooleanProperty m_isMC{this, "isMC", false};
  BooleanProperty m_doRefit{this, "doRefit", false};
  BooleanProperty m_useTrackSelectionTool{this, "UseTrackSelectionTool", false};
  BooleanProperty m_doIP{this, "doIPextrToPV", false};
  BooleanProperty m_doFourMuAnalysis{this, "doFourMuAnalysis", false};
  BooleanProperty m_storeZmumuNtuple{this, "StoreZmumuNtuple", true};
  BooleanProperty m_skipMS{this, "skipMS", false};
  BooleanProperty m_useCustomMuonSelector{this, "useCustomMuonSelector", false};
  IntegerProperty m_minGoodLumiBlock{this, "MinLumiBlock", 0, "minimum lumiblock number to be accepted"};
  IntegerProperty m_maxGoodLumiBlock{this, "MaxLumiBlock", 0, "maximum lumiblock number to be accepted"};


  /** @brief The track refitter */
  PublicToolHandle<IegammaTrkRefitterTool> m_TrackRefitter1{this, "ReFitterTool1", "", "ToolHandle for track fitter implementation"};

  /** @brief The track refitter */
  PublicToolHandle<IegammaTrkRefitterTool> m_TrackRefitter2{this, "ReFitterTool2", "", "ToolHandle for track fitter implementation"};

  /** @brief tool to extrapolate tracks to BL*/
  PublicToolHandle<Reco::ITrackToVertex> m_trackToVertexTool{this, "TrackToVertexTool", "Reco::TrackToVertex"};

  /* /\** @brief The trigger decision tool *\/ */
  PublicToolHandle<Trig::TrigDecisionTool> m_triggerDecision{"Trig::TrigDecisionTool/TrigDecisionTool"}; 


  /* /\** @brief The trigger decision tool *\/ */
  PublicToolHandle<Trig::IMatchingTool> m_triggerMatching{"Trig::MatchingTool/MatchingTool"}; 

  /** @brief The track selection Tool */
  PublicToolHandle<InDet::IInDetTrackSelectionTool> m_selTool{this, "TrackSelectionTool", "InDet::InDetTrackSelectionTool/TrackSelectionTool"};


  /** Needed for IP resolution studies **/
  PublicToolHandle<Trk::ITrackToVertexIPEstimator> m_trackToVertexIPEstimator{this, "TrackToVertexIPEstimator", "Trk::TrackToVertexIPEstimator"};

  /** used for truth parameters**/
  SG::ReadCondHandleKey<InDet::BeamSpotData> m_beamSpotKey { this, "BeamSpotKey", "BeamSpotData", "SG key for beam spot" };
  PublicToolHandle<Trk::IExtrapolator> m_extrapolator{this, "Extrapolator", "Trk::Extrapolator/AtlasExtrapolator"};

  /** used to pass a custom muon selector **/
  PublicToolHandle<CP::IMuonSelectionTool> m_muonSelector{this, "MuonSelector", "CP::MuonSelectionTool/MuonSelectionTool"}; 

  //Validation Ntuple variables
  //!< boolean to switch to validation mode
  BooleanProperty m_validationMode{this, "ValidationMode", true};

  //!< validation tree name - to be acessed by this from root
  StringProperty m_commonTreeName{this, "commonTree", "commonTree"};        //Tree containing all track collections
  StringProperty m_defaultTreeName{this, "DefaultTree", "Default_Particle"};       //Default Tracks
  StringProperty m_IDTreeName{this, "IDTree", "ID_InDetTrackParticle"};            //Default ID Tracks
  StringProperty m_refit1TreeName{this, "Refit1Tree", "Refit1_SiAndTRT"};        //Refit ID Tracks
  StringProperty m_refit2TreeName{this, "Refit2Tree", "Refit2_SiOnly"};        //Refit ID Tracks
  std::string                     m_truthTreeName{"TruthParams"};         //Truth Tracks
  StringProperty m_combTreeName{this, "CBTree", "CombinedTrackParticle"};          //Combined Staco
  StringProperty m_MSTreeName{this, "MSTree", "MS_TrackParticle"};            //MS tracks
  std::string                     m_FourMuTreeName{"FourMu"};        //Four lepton tree



  //!< validation tree description - second argument in TTree
  std::string                     m_ValidationTreeDescription{"Small Tree for Zmumu fits"};

  //!< stream/folder to for the TTree to be written out
  StringProperty m_commonTreeFolder{this, "commonTreeFolder", "/ZmumuValidation/common"};
  StringProperty m_defaultTreeFolder{this, "defaultTreeFolder", "/ZmumuValidation/default"};
  StringProperty m_IDTreeFolder{this, "IDTreeFolder", "/ZmumuValidation/ID"};
  StringProperty m_refit1TreeFolder{this, "refit1TreeFolder", "/ZmumuValidation/refit1"};
  StringProperty m_refit2TreeFolder{this, "refit2TreeFolder", "/ZmumuValidation/refit2"};
  StringProperty m_truthTreeFolder{this, "truthTreeFolder", "/ZmumuValidation/truth"};
  StringProperty m_combTreeFolder{this, "combTreeFolder", "/ZmumuValidation/comb"};
  StringProperty m_MSTreeFolder{this, "MSTreeFolder", "/ZmumuValidation/ms"};
  StringProperty m_FourMuTreeFolder{this, "FourMuTreeFolder", "/ZmumuValidation/fourmu"};

  //!< Root Validation Tree
  TTree*                          m_commonTree{nullptr};
  TTree*                          m_defaultTree{nullptr};
  TTree*                          m_IDTree{nullptr};
  TTree*                          m_refit1Tree{nullptr};
  TTree*                          m_refit2Tree{nullptr};
  TTree*                          m_truthTree{nullptr};
  TTree*                          m_combTree{nullptr};
  TTree*                          m_MSTree{nullptr};
  TTree*                          m_FourMuTree{nullptr};




  BooleanProperty m_doRemoval{this, "UnbiasVertex", true};
  BooleanProperty m_doDebug{this, "doZmumuEventDebug", false};

  ToolHandle< CP::ITrackVertexAssociationTool > m_Trk2VtxAssociationTool{"CP::TrackVertexAssociationTool", this};

  /* vertex */
  SG::ReadHandleKey<xAOD::VertexContainer> m_vertexKey { this, "VertexContainer", "PrimaryVertices", "primary vertex container" };
  
  /** IDTtacks **/
  SG::ReadHandleKey<xAOD::TrackParticleContainer> m_trackContainerName{this, "trackContainerName", "InDetTrackParticles"};


  StringProperty m_truthName{this, "TrackTruthName", "TrackTruthCollection"};          /// Track(Particle)TruthCollection input name
  StringProperty m_trackParticleName{this, "TrackParticleName", "CombinedTrackParticle"};  /// TrackParticle input name
  StringProperty m_truthLinkVecName{this, "xAODTruthLinkVector", "xAODTruthLinks"};   /// link vector to map HepMC onto xAOD truth

  // cut flow histogram
  TH1F*                           m_h_cutflow{};

  unsigned int  m_runNumber{};
  unsigned int  m_evtNumber{};
  unsigned int  m_lumi_block{};
  unsigned int  m_event_mu{};
  float         m_event_weight{};
  int           m_triggerPrescale{};
  std::string m_triggerName;
  unsigned int  m_nVertex{};
  float         m_beamposX{};
  float         m_beamposY{};

  double m_positive_px{};
  double m_positive_py{};
  double m_positive_pt{};
  double m_positive_pz{};
  double m_positive_phi{};
  double m_positive_eta{};
  double m_positive_z0{};
  double m_positive_d0{};
  double m_positive_z0_err{};
  double m_positive_d0_err{};
  double m_positive_sigma_pt{};
  double m_positive_z0_PV{};
  double m_positive_d0_PV{};
  double m_positive_z0_PVerr{};
  double m_positive_d0_PVerr{};
  double m_positive_qoverp{};
  double m_positive_sigma_qoverp{};
  int m_positive_1_vtx{};
  int m_positive_parent{};

  double m_positive_2_px{};
  double m_positive_2_py{};
  double m_positive_2_pz{};
  double m_positive_2_z0{};
  double m_positive_2_d0{};
  double m_positive_2_z0_err{};
  double m_positive_2_d0_err{};
  double m_positive_2_z0_PV{};
  double m_positive_2_d0_PV{};
  double m_positive_2_z0_PVerr{};
  double m_positive_2_d0_PVerr{};
  int m_positive_2_vtx{};

  double m_negative_px{};
  double m_negative_py{};
  double m_negative_pt{};
  double m_negative_pz{};
  double m_negative_phi{};
  double m_negative_eta{};
  double m_negative_z0{};
  double m_negative_d0{};  
  double m_negative_z0_err{};
  double m_negative_d0_err{};
  double m_negative_sigma_pt{};
  double m_negative_z0_PV{};
  double m_negative_d0_PV{};
  double m_negative_z0_PVerr{};
  double m_negative_d0_PVerr{};
  double m_negative_qoverp{};
  double m_negative_sigma_qoverp{};
  int m_negative_1_vtx{};
  int m_negative_parent{};

  double m_negative_2_px{};
  double m_negative_2_py{};
  double m_negative_2_pz{};
  double m_negative_2_z0{};
  double m_negative_2_d0{};
  double m_negative_2_z0_err{};
  double m_negative_2_d0_err{};
  double m_negative_2_z0_PV{};
  double m_negative_2_d0_PV{};
  double m_negative_2_z0_PVerr{};
  double m_negative_2_d0_PVerr{};
  int m_negative_2_vtx{};

  // electrons in four leptons analysis
  double m_el_negative1_px{};
  double m_el_negative1_py{};
  double m_el_negative1_pz{};
  double m_el_negative1_z0{};
  double m_el_negative1_d0{};
  double m_el_negative1_z0_err{};
  double m_el_negative1_d0_err{};
  double m_el_negative1_z0_PV{};
  double m_el_negative1_d0_PV{};
  double m_el_negative1_z0_PVerr{};
  double m_el_negative1_d0_PVerr{};
  int    m_el_negative1_vtx{};

  double m_el_negative2_px{};
  double m_el_negative2_py{};
  double m_el_negative2_pz{};
  double m_el_negative2_z0{};
  double m_el_negative2_d0{};
  double m_el_negative2_z0_err{};
  double m_el_negative2_d0_err{};
  double m_el_negative2_z0_PV{};
  double m_el_negative2_d0_PV{};
  double m_el_negative2_z0_PVerr{};
  double m_el_negative2_d0_PVerr{};
  int    m_el_negative2_vtx{};

  double m_el_positive1_px{};
  double m_el_positive1_py{};
  double m_el_positive1_pz{};
  double m_el_positive1_z0{};
  double m_el_positive1_d0{};
  double m_el_positive1_z0_err{};
  double m_el_positive1_d0_err{};
  double m_el_positive1_z0_PV{};
  double m_el_positive1_d0_PV{};
  double m_el_positive1_z0_PVerr{};
  double m_el_psoitive1_d0_PVerr{};
  int    m_el_positive1_vtx{};

  double m_el_positive2_px{};
  double m_el_positive2_py{};
  double m_el_positive2_pz{};
  double m_el_positive2_z0{};
  double m_el_positive2_d0{};
  double m_el_positive2_z0_err{};
  double m_el_positive2_d0_err{};
  double m_el_positive2_z0_PV{};
  double m_el_positive2_d0_PV{};
  double m_el_positive2_z0_PVerr{};
  double m_el_psoitive2_d0_PVerr{};
  int    m_el_positive2_vtx{};

  //
  double m_4mu_minv{};

  double m_pv_x{};
  double m_pv_y{};
  double m_pv_z{};
  unsigned int m_nTrkInVtx{};

  double m_met{};
  double m_metphi{};

  // common tree
  std::vector<float> m_IDTrack_pt;
  std::vector<float> m_CBTrack_pt;
  std::vector<float> m_Refit1_pt;
  std::vector<float> m_Refit2_pt;
  std::vector<float> m_Truth_pt;

  std::vector<float> m_IDTrack_eta;
  std::vector<float> m_CBTrack_eta;
  std::vector<float> m_Refit1_eta;
  std::vector<float> m_Refit2_eta;
  std::vector<float> m_Truth_eta;

  std::vector<float> m_IDTrack_phi;
  std::vector<float> m_CBTrack_phi;
  std::vector<float> m_Refit1_phi;
  std::vector<float> m_Refit2_phi;
  std::vector<float> m_Truth_phi;

  std::vector<float> m_IDTrack_d0;
  std::vector<float> m_CBTrack_d0;
  std::vector<float> m_Refit1_d0;
  std::vector<float> m_Refit2_d0;
  std::vector<float> m_Truth_d0;

  std::vector<float> m_IDTrack_z0;
  std::vector<float> m_CBTrack_z0;
  std::vector<float> m_Refit1_z0;
  std::vector<float> m_Refit2_z0;
  std::vector<float> m_Truth_z0;

  std::vector<float> m_IDTrack_qoverp;
  std::vector<float> m_CBTrack_qoverp;
  std::vector<float> m_Refit1_qoverp;
  std::vector<float> m_Refit2_qoverp;
  std::vector<float> m_Truth_qoverp;

  std::vector<int> m_Truth_parent;

  std::vector<float> m_IDTrack_sigma_pt;
  std::vector<float> m_CBTrack_sigma_pt;
  std::vector<float> m_Refit1_sigma_pt;
  std::vector<float> m_Refit2_sigma_pt;

  std::vector<float> m_IDTrack_sigma_d0;
  std::vector<float> m_CBTrack_sigma_d0;
  std::vector<float> m_Refit1_sigma_d0;
  std::vector<float> m_Refit2_sigma_d0;

  std::vector<float> m_IDTrack_sigma_z0;
  std::vector<float> m_CBTrack_sigma_z0;
  std::vector<float> m_Refit1_sigma_z0;
  std::vector<float> m_Refit2_sigma_z0;

  std::vector<float> m_IDTrack_sigma_qoverp;
  std::vector<float> m_CBTrack_sigma_qoverp;
  std::vector<float> m_Refit1_sigma_qoverp;
  std::vector<float> m_Refit2_sigma_qoverp;

  std::vector<int> m_nBLhits;
  std::vector<int> m_nPIXhits;
  std::vector<int> m_nSCThits;
  std::vector<int> m_nTRThits;

  //
  StringProperty m_sTriggerChainName{this, "triggerChainName", ""};
  StringProperty m_outputTracksName{this, "OutputTracksName", "ZmumuTracks"};
  StringProperty m_MuonQualityName{this, "MuonQuality", "Medium"};

  // needed to handle EventInfo now.. 2/8/21 (prob. rel.22)
  SG::ReadHandleKey<xAOD::EventInfo> m_EventInfoKey{this, "EventInfoKey", "EventInfo"};
};
//==============================================================================

#endif
