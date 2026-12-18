/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "PhysValExampleGM.h"
#include "AthenaMonitoringKernel/Monitored.h"

#include "xAODBase/IParticle.h"

#include "CLHEP/Units/SystemOfUnits.h"
using CLHEP::GeV;

StatusCode PhysValExampleGM::initialize()
{
  ATH_CHECK(m_evtMonTool.retrieve());
  ATH_CHECK(m_eleMonTool.retrieve());
  ATH_CHECK(m_photonMonTool.retrieve());
  ATH_CHECK(m_muonMonTool.retrieve());
  if (m_doExTau) ATH_CHECK(m_tauMonTool.retrieve());
  ATH_CHECK(m_trkVtxMonTool.retrieve());
  if (m_doExJet) ATH_CHECK(m_jetMonTool.retrieve());
  if (m_doExMET) ATH_CHECK(m_metMonTool.retrieve());

  ATH_CHECK(m_eventInfoKey.initialize());
  ATH_CHECK(m_eleKey.initialize());
  ATH_CHECK(m_photonKey.initialize());
  ATH_CHECK(m_muonKey.initialize());
  ATH_CHECK(m_tauKey.initialize(m_doExTau));
  ATH_CHECK(m_trkKey.initialize());
  ATH_CHECK(m_vtxKey.initialize());
  ATH_CHECK(m_jetKey.initialize(m_doExJet));
  ATH_CHECK(m_metKey.initialize(m_doExMET));

  return StatusCode::SUCCESS;
}


StatusCode PhysValExampleGM::execute(const EventContext& ctx) const {
  SG::ReadHandle<xAOD::EventInfo> eventInfo(m_eventInfoKey, ctx);
  fill(*eventInfo);

  SG::ReadHandle<xAOD::ElectronContainer> electrons(m_eleKey, ctx);
  fill(*electrons, "Electron", *eventInfo);

  SG::ReadHandle<xAOD::PhotonContainer> photons(m_photonKey, ctx);
  fill(*photons, "Photon", *eventInfo);

  SG::ReadHandle<xAOD::MuonContainer> muons(m_muonKey, ctx);
  fill(*muons, "Muon", *eventInfo);

  if(m_doExTau) {
    SG::ReadHandle<xAOD::TauJetContainer> taus(m_tauKey, ctx);
    fill(*taus, "Tau", *eventInfo);
  }

  SG::ReadHandle<xAOD::TrackParticleContainer> tracks(m_trkKey, ctx);
  SG::ReadHandle<xAOD::VertexContainer> vertices(m_vtxKey, ctx);
  fill(*tracks, *vertices, *eventInfo);

  if(m_doExJet) {
    SG::ReadHandle<xAOD::JetContainer> jets(m_jetKey, ctx);
    fill(*jets, "Jet", *eventInfo);
  }

  if(m_doExMET) {
    SG::ReadHandle<xAOD::MissingETContainer> met_container(m_metKey, ctx);
    const xAOD::MissingET* met = (*met_container)["FinalClus"];
    fill(*met, *eventInfo);
  }
  
  return StatusCode::SUCCESS;
}


void PhysValExampleGM::fill(const xAOD::EventInfo& evt) const {
  const auto weight = evt.beamSpotWeight();

  auto beamSpotWeight = Monitored::Scalar<float>
    ("EventInfo_beamSpotWeight", weight);

  auto avgIntPerX = Monitored::Scalar<float>
    ("EventInfo_averageInteractionsPerCrossing", evt.averageInteractionsPerCrossing());
  auto actualIntPerX = Monitored::Scalar<float>
    ("EventInfo_actualInteractionsPerCrossing", evt.actualInteractionsPerCrossing());
  auto beamPosSigmaX = Monitored::Scalar<float>
    ("EventInfo_beamPosSigmaX", evt.beamPosSigmaX());
  auto beamPosSigmaY = Monitored::Scalar<float>
    ("EventInfo_beamPosSigmaY", evt.beamPosSigmaY());
  auto beamPosSigmaXY = Monitored::Scalar<float>
    ("EventInfo_beamPosSigmaXY", evt.beamPosSigmaXY());
  auto beamPosSigmaZ = Monitored::Scalar<float>
    ("EventInfo_beamPosSigmaZ", evt.beamPosSigmaZ());

  auto mon = Monitored::Group(m_evtMonTool, beamSpotWeight, avgIntPerX, actualIntPerX,
			      beamPosSigmaX, beamPosSigmaY, beamPosSigmaXY, beamPosSigmaZ);
}

void PhysValExampleGM::fill(const xAOD::IParticleContainer& particles,
			    const std::string& type,
			    const xAOD::EventInfo& evt) const {

  ToolHandle<GenericMonitoringTool> tool;
  if(type=="Jet") tool = m_jetMonTool;
  else if(type=="Electron") tool = m_eleMonTool;
  else if(type=="Photon") tool = m_photonMonTool;
  else if(type=="Muon") tool = m_muonMonTool;
  else if(type=="Tau") tool = m_tauMonTool;

  float weight = evt.beamSpotWeight();
  auto beamSpotWeight = Monitored::Scalar<float>("beamSpotWeight", weight);
  // Need a vector for vector plots
  std::vector<float> weights(particles.size(), weight);
  auto beamSpotWeights = Monitored::Collection("beamSpotWeights", weights);

  auto n = Monitored::Scalar<int> ( "Summary_"+type+"_n", particles.size() );

  auto et = Monitored::Collection
    ( "Summary_"+type+"_et", particles,
      []( const xAOD::IParticle* p ) { return p->pt()/GeV; } );
  auto eta = Monitored::Collection
    ( "Summary_"+type+"_eta", particles,
      []( const xAOD::IParticle* p ) { return p->eta(); });
  auto phi = Monitored::Collection
    ( "Summary_"+type+"_phi", particles,
      []( const xAOD::IParticle* p ) { return p->phi(); } );

  const xAOD::IParticle* lead = nullptr;
  for(const xAOD::IParticle* part : particles) {
    if(!lead || part->pt()>lead->pt()) lead = part;
  }

  if(lead) {
    auto lead_et = Monitored::Scalar<float>
      ( "Summary_"+type+"_lead_et", lead->pt()/GeV );
    auto lead_eta = Monitored::Scalar<float>
      ( "Summary_"+type+"_lead_eta", lead->eta() );
    auto lead_phi = Monitored::Scalar<float>
      ( "Summary_"+type+"_lead_phi", lead->phi() );

    auto mon = Monitored::Group(tool, beamSpotWeight, beamSpotWeights,
				n, et, eta, phi,
				lead_et, lead_eta, lead_phi);
  } else {
    auto mon = Monitored::Group(tool, beamSpotWeight, beamSpotWeights,
				n, et, eta, phi);
  }
}

void PhysValExampleGM::fill(const xAOD::TrackParticleContainer& tracks,
			    const xAOD::VertexContainer& vertices,
			    const xAOD::EventInfo& evt) const {

  float weight = evt.beamSpotWeight();
  auto beamSpotWeight = Monitored::Scalar<float>("beamSpotWeight", weight);

  auto ntrk = Monitored::Scalar<int> ( "Summary_TrackAndVertex_ntrk", tracks.size() );
  auto nvtx = Monitored::Scalar<int> ( "Summary_TrackAndVertex_nvtx", vertices.size() );

  // Need a vector for vector plots with vertices
  std::vector<float> weights(vertices.size(), weight);
  auto beamSpotWeights = Monitored::Collection("beamSpotWeights", weights);

  auto x = Monitored::Collection
    ( "Summary_TrackAndVertex_x", vertices,
      []( const xAOD::Vertex* vtx ) { return vtx->x(); });
  auto y = Monitored::Collection
    ( "Summary_TrackAndVertex_y", vertices,
      []( const xAOD::Vertex* vtx ) { return vtx->y(); });
  auto z = Monitored::Collection
    ( "Summary_TrackAndVertex_z", vertices,
      []( const xAOD::Vertex* vtx ) { return vtx->z(); });

  auto mon = Monitored::Group(m_trkVtxMonTool, beamSpotWeight, beamSpotWeights,
			      ntrk, nvtx, x, y, z);
}

void PhysValExampleGM::fill(const xAOD::MissingET& met,
			    const xAOD::EventInfo& evt) const {

  float weight = evt.beamSpotWeight();
  auto beamSpotWeight = Monitored::Scalar<float>("beamSpotWeight", weight);

  auto Ex = Monitored::Scalar<float> ( "Summary_MET_Ex", met.mpx()/GeV );
  auto Ey = Monitored::Scalar<float> ( "Summary_MET_Ey", met.mpy()/GeV );
  auto Et = Monitored::Scalar<float> ( "Summary_MET_Et", met.met()/GeV );
  auto SumEt = Monitored::Scalar<float> ( "Summary_MET_SumEt", met.sumet()/GeV );

  auto mon = Monitored::Group(m_metMonTool, beamSpotWeight, Ex, Ey, Et, SumEt);
}
