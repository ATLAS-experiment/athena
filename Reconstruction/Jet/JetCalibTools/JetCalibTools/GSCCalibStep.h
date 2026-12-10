///////////////////////// -*- C++ -*- /////////////////////////////

/*
  Copyright (C) 2002-2024 CERN for the benefit of the ATLAS collaboration
*/

// GSCCalibStep.h 
// Header file for class GSCCalibStep
/////////////////////////////////////////////////////////////////// 
#ifndef JETCALIBTOOLS_GSCCALIBSTEP_H
#define JETCALIBTOOLS_GSCCALIBSTEP_H 1

#include <string>

#include "AsgTools/AsgTool.h"
#include "AsgTools/AsgToolMacros.h"
#include "AsgTools/ToolHandle.h"
#include <AsgTools/PropertyWrapper.h>

#include "AsgDataHandles/ReadDecorHandle.h"
#include "AsgDataHandles/ReadHandleKey.h"

#include "JetAnalysisInterfaces/IJetCalibStep.h"
#include "JetAnalysisInterfaces/IVarTool.h"

#include "xAODEventInfo/EventInfo.h"
#include "xAODTracking/VertexContainer.h"

class GSCCalibStep
  : public asg::AsgTool,
    virtual public IJetCalibStep {

  ASG_TOOL_CLASS(GSCCalibStep, IJetCalibStep)

public:
  /// Constructor with parameters: 
  GSCCalibStep(const std::string& name = "GSCCalibStep");

  virtual StatusCode initialize() override;
  virtual StatusCode calibrate(xAOD::JetContainer&) const override;

private:
  Gaudi::Property<std::string> m_jetInScale {this, "InScale", "JetEtaJESScaleMomentum", "Starting jet scale"};
  Gaudi::Property<std::string> m_jetOutScale {this, "OutScale", "JetGSCScaleMomentum", "Ending jet scale"};

  ToolHandleArray<JetHelper::IVarTool> m_histoReaderEM3 = {this , "HistoReaderEM3", {}, "EM3 histo reader" };
  ToolHandleArray<JetHelper::IVarTool> m_histoReaderChargedFraction = {this , "HistoReaderChargedFraction", {}, "ChargedFraction histo reader" };
  ToolHandleArray<JetHelper::IVarTool> m_histoReaderTile0 = {this , "HistoReaderTile0", {}, "Tile0 histo reader" };
  ToolHandleArray<JetHelper::IVarTool> m_histoReaderPunchThrough = {this , "HistoReaderPunchThrough", {}, "PunchThrough histo reader" };
  ToolHandleArray<JetHelper::IVarTool> m_histoReaderNTrk = {this , "HistoReaderNTrk", {}, "nTrk histo reader" };
  ToolHandleArray<JetHelper::IVarTool> m_histoReaderTrackWidth = {this , "HistoReaderTrackWidth", {}, "trackWIDTH histo reader" };

  /// Booleans to apply calibration steps:
  Gaudi::Property<bool> m_applyChargedFraction {this, "ApplyChargedFraction", true, "Boolean to turn on/off chargedFraction correction"};
  Gaudi::Property<bool> m_applyTile0 {this, "ApplyTile0", true, "Boolean to turn on/off Tile0 correction"};
  Gaudi::Property<bool> m_applyEM3 {this, "ApplyEM3", true, "Boolean to turn on/off EM3 correction"};
  Gaudi::Property<bool> m_applyNTrk {this, "ApplyNTrk", true, "Boolean to turn on/off Ntrk correction"};
  Gaudi::Property<bool> m_applyTrackWidth {this, "ApplyTrackWidth", true, "Boolean to turn on/off trackWidth correction"};

  /// Properties for the punch-through correction:
  Gaudi::Property<bool> m_applyPunchThrough {this, "ApplyPunchThrough", false, "Boolean to turn on punch-through correction"};
  Gaudi::Property<std::vector<double>> m_punchThroughEtaBins {this, "PunchThroughEtaBins", {}, "Eta bins for punch through correction"};
  Gaudi::Property<float> m_punchThroughMinPt{ this, "PunchThroughMinPt", 50000., "pT threshold for punch-through correction"};
  Gaudi::Property<float> m_punchThroughMinNSegments{ this, "PunchThroughMinNSegments", 20, "Nsegments threshold for punch-through correction"};
  Gaudi::Property<std::string> m_ghostMuSegCountName {this, "MuonSegmentCountName","GhostMuonSegmentCount", "Name of ghost muon segment count decoration"};
  SG::ConstAccessor<int> m_ghostMuSegCountAcc {m_ghostMuSegCountName};

  /// Functions for retrieving the correction factors
  float getChargedFractionResponse(const xAOD::Jet& jet, const JetHelper::JetContext& jc, uint etabin) const;
  float getTile0Response(const xAOD::Jet& jet, const JetHelper::JetContext& jc, uint etabin) const;
  float getEM3Response(const xAOD::Jet& jet, const JetHelper::JetContext& jc, uint etabin) const;
  float getPunchThroughResponse(const xAOD::Jet& jet, const JetHelper::JetContext& jc, double eta_det) const;
  float getNTrkResponse(const xAOD::Jet& jet, const JetHelper::JetContext& jc, uint etabin) const;
  float getTrackWIDTHResponse(const xAOD::Jet& jet, const JetHelper::JetContext& jc, uint etabin) const;

  /// Retrieve hard scatter vertex for its index. Return nullptr if one cannot be found
  const xAOD::Vertex *findHSVertex(const xAOD::VertexContainer& vertices) const;
  SG::ReadHandleKey<xAOD::VertexContainer> m_vertexContainerKey{this, "VertexContainerKey", "PrimaryVertices", "SG key for input vertex container"};
  /// EventInfo to retrieve PV index for analyses choosing their own PV (e.g. H to yy)
  SG::ReadHandleKey<xAOD::EventInfo> m_eventInfoKey{this, "EventInfoKey", "EventInfo"};

}; 

#endif
