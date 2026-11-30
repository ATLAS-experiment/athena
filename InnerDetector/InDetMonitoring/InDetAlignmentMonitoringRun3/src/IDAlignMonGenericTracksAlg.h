/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef IDAlignMonGenericTracksAlg_H
#define IDAlignMonGenericTracksAlg_H

// **********************************************************************
// IDAlignMonGenericTracksAlg.h
// AUTHORS: Beate Heinemann, Tobias Golling
// Adapted to AthenaMT 2021 by Per Johansson
// **********************************************************************

#include "TrkVertexFitterInterfaces/ITrackToVertexIPEstimator.h"

#include "GaudiKernel/StatusCode.h"
#include "GaudiKernel/EventContext.h"

#include "AthenaMonitoring/AthMonitorAlgorithm.h"
#include "AthenaMonitoringKernel/Monitored.h"
#include "EventPrimitives/EventPrimitives.h"
#include "EventPrimitives/EventPrimitivesHelpers.h"

#include "xAODTracking/TrackParticle.h"
#include "xAODTracking/TrackParticleContainer.h"
#include "xAODTracking/Vertex.h"
#include "xAODTracking/VertexContainer.h"
#include "BeamSpotConditionsData/BeamSpotData.h"
#include "StoreGate/ReadHandleKey.h"

//------------TrackMon------------
#include "TrkToolInterfaces/ITrackHoleSearchTool.h"
#include "InDetTrackSelectionTool/IInDetTrackSelectionTool.h"
#include "InDetAlignGenTools/IInDetAlignHitQualSelTool.h"
#include "TrkTrack/Track.h"
#include "TrkTrack/TrackCollection.h"

#include "TrkTrackSummary/TrackSummary.h"
#include "TrkToolInterfaces/ITrackSummaryTool.h"

#include <map>
#include <string>
#include <vector>

class AtlasDetectorID;
class PixelID;
class SCT_ID;
class TRT_ID;

namespace Trk  { 
  class Track;
  class VxTrackAtVertex;
}


class IDAlignMonGenericTracksAlg : public AthMonitorAlgorithm {

public:

  using AthMonitorAlgorithm::AthMonitorAlgorithm;
  virtual ~IDAlignMonGenericTracksAlg();
  virtual StatusCode initialize() override;
  virtual StatusCode fillHistograms( const EventContext& ctx ) const override;

protected:

 bool m_hasBeamCondSvc = false;

private:

  bool fillVertexInformation(std::map<const xAOD::TrackParticle*, const xAOD::Vertex*>& trackVertexMapTP, const EventContext& ctx ) const;
  static const Trk::Track*   getTrkTrack(const Trk::VxTrackAtVertex*);
  const xAOD::Vertex* findAssociatedVertexTP(const std::map<const xAOD::TrackParticle*, const xAOD::Vertex*>& trackVertexMapTP, const xAOD::TrackParticle *) const;

  const AtlasDetectorID*                m_idHelper{};
  const PixelID*                        m_pixelID{};
  const SCT_ID*                         m_sctID{}; 
  const TRT_ID*                         m_trtID{}; 

  // Building Tool Maps for the Hit Maps 
  static const int m_nSiBlayers{4}; 
  static const int m_nSCTEClayers{9}; 
  std::vector<int> m_measurements_vs_Eta_Phi_pix_b;
  std::vector<int> m_measurements_vs_Eta_Phi_pix_ec;
  std::vector<int> m_measurements_vs_Eta_Phi_sct_b_s0;
  std::vector<int> m_measurements_vs_Eta_Phi_sct_b_s1;
  std::vector<int> m_measurements_vs_Eta_Phi_sct_eca_s0;
  std::vector<int> m_measurements_vs_Eta_Phi_sct_eca_s1;
  std::vector<int> m_measurements_vs_Eta_Phi_sct_ecc_s0;
  std::vector<int> m_measurements_vs_Eta_Phi_sct_ecc_s1;
  
  BooleanProperty m_extendedPlots{this, "useExtendedPlots", false};
  FloatProperty m_d0Range{this, "d0Range", 2.0};
  FloatProperty m_d0BsRange{this, "d0BsRange", 0.5};
  FloatProperty m_pTRange{this, "pTRange", 0.0F};
  FloatProperty m_z0Range{this, "z0Range", 250.0};
  FloatProperty m_etaRange{this, "etaRange", 3.0};
  IntegerProperty m_NTracksRange{this, "NTracksRange", 200};
  float m_barrelEta{0.8}; //Tracks between -0.8 & 0.8 are considered as Barrel Tracks, otherwise are End-Caps
  BooleanProperty m_doIP{this, "doIP", false};
  bool  m_doHitQuality{false};
  BooleanProperty m_applyTrkSel{this, "ApplyTrackSelection", true};
  
  SG::ReadHandleKey<xAOD::VertexContainer> m_VxPrimContainerName{this,"vxPrimContainerName","PrimaryVertices","Primary Vertices for Alignment Monitoring"};
  SG::ReadHandleKey<TrackCollection> m_tracksKey  {this, "TrackName2", "ExtendedTracks", "track data key"};
  SG::ReadHandleKey<TrackCollection> m_tracksName {this, "TrackName",  "ExtendedTracks", "track data key"};
  SG::ReadCondHandleKey<InDet::BeamSpotData> m_beamSpotKey { this, "BeamSpotKey", "BeamSpotData", "SG key for beam spot" };

  ToolHandle<InDet::IInDetTrackSelectionTool> m_trackSelection{this, "TrackSelectionTool", "InDet::InDetTrackSelectionTool/TrackSelectionTool"}; // baseline
  PublicToolHandle<IInDetAlignHitQualSelTool>  m_hitQualityTool{this, "HitQualityTool", ""};
  ToolHandle< Trk::ITrackToVertexIPEstimator >  m_trackToVertexIPEstimator
     {this,"TrackToVertexIPEstimator","Trk::TrackToVertexIPEstimator",""};
  
  StringProperty m_Pixel_Manager{this, "Pixel_Manager", ""};
  StringProperty m_SCT_Manager{this, "SCT_Manager", ""};
  StringProperty m_TRT_Manager{this, "TRT_Manager", ""};

};

#endif
