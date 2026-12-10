/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef JETCALIBTOOLS_JETPILEUP1DRESIDUALCALIBSTEP_H
#define JETCALIBTOOLS_JETPILEUP1DRESIDUALCALIBSTEP_H 1

/* Pileup1DResidualCalibStep performs the 1 step of the jet calibration
 *
 *  - area subtraction in the form  pT_corr = pT - rho xpT_area 
 *  - residual correction (1D version)
 *
 * Date: Jan  2024
 */

#include "xAODTracking/VertexContainer.h"
#include "xAODEventShape/EventShape.h"
#include "xAODEventInfo/EventInfo.h"

#include "AsgTools/AsgTool.h"
#include "AsgTools/ToolHandle.h"
#include "AsgDataHandles/ReadHandleKey.h"
#include "AsgDataHandles/ReadDecorHandleKey.h"
#include "AsgTools/PropertyWrapper.h"
#include "JetAnalysisInterfaces/IJetCalibStep.h"


class NPVBeamspotCorrection;
class TAxis;

namespace PUCorrection {
  struct PU3DCorrectionHelper;
}

class Pileup1DResidualCalibStep   : public asg::AsgTool,
				    virtual public IJetCalibStep
{

  ASG_TOOL_CLASS(Pileup1DResidualCalibStep, IJetCalibStep) 

 public:
  Pileup1DResidualCalibStep(const std::string& name="Pileup1DResidualCalibStep");

  virtual StatusCode initialize() override;

  // Apply calibration to jet inside given JetContainer (IJetCalibStep interface)
  virtual StatusCode calibrate(xAOD::JetContainer& jetCont) const override;

  // residual calculation (made public for debuging ?)
  double getResidualOffset ( double abseta, double mu, double NPV, int nJet, bool MuOnly, bool NOnly ) const;
  
 private:

  // Internl helper function 
  double getResidualOffsetET(double abseta, double mu, double NPV, int nJet, bool MuOnly, bool NOnly,
                             const std::vector<double>& OffsetMu,
                             const std::vector<double>& OffsetNPV,
                             const std::vector<double>& OffsetNjet,
                             const TAxis *OffsetBins) const;

  
  double getNPVBeamspotCorrection(double NPV) const;



  
  Gaudi::Property<bool> m_isData{this, "IsData", false, "Is the input data?"};
  Gaudi::Property<bool> m_doJetArea{this, "DoJetArea", false, "should the area correction be applied?"};

  SG::ReadDecorHandleKey<xAOD::EventInfo> m_muKey {this, "AverageInteractionsPerCrossingKey",
      "EventInfo.averageInteractionsPerCrossing","Decoration for Average Interaction Per Crossing"};

  
  SG::ReadHandleKey<xAOD::EventShape> m_rhoKey{this, "RhoKey", "auto"};
  SG::ReadHandleKey<xAOD::VertexContainer> m_vertexContainerKey{this, "VertexContainerKey", "PrimaryVertices", "Primary vertex container used to count NPV"};

  
  Gaudi::Property<bool> m_doMuOnly{this, "ApplyOnlyMuResidual", false, "only mu residual correction will be applied"};   // only used in ResidualOffsetCorrection
  Gaudi::Property<bool> m_doNPVOnly{this, "ApplyOnlyNPVResidual", false, "only NPV residual correction will be applied"}; // only used in ResidualOffsetCorrection
  Gaudi::Property<bool> m_doNJetOnly{this, "ApplyOnlyNJetResidual", false, "only NJet residual correction will be applied"}; // only used in ResidualOffsetCorrection

  Gaudi::Property<float> m_refNPV{this , "DefaultNPVRef", -99., "Reference NPV of the residual correction"};
  Gaudi::Property<float> m_refMu{this , "DefaultMuRef", -99., "Reference mu of the residual correction"};
  Gaudi::Property<float> m_refNJet{this , "DefaultNJetRef", -99., "Reference NJet of the residual correction"};
  Gaudi::Property<float> m_muSF{this , "MuScaleFactor", 1., "Scale factor applied to mu in MC"};

  SG::ReadHandleKey<xAOD::JetContainer> m_nJetContainerKey {this, "NJetContainerKey",
							    "","a jet container such as HLT_xAOD__JetContainer_a4tcemsubjesISFS"};

  Gaudi::Property<bool> m_useNJet{this , "UseNJet", false, "Use NJet instead of NPV in the residual correction"};
  Gaudi::Property<int> m_nJetThreshold{this , "NJetThreshold", 20, "pT threshold [GeV] of jets counted for NJet"};

  

  Gaudi::Property<std::vector<double> > m_absEtaBins{this, "AbsEtaBins", {} ,"abs(eta) bin edges of the residual correction"};  
  Gaudi::Property<std::vector<double> > m_resOffsetMu{this, "MuTerm", {} ,"Parameters of the mu term"};  
  Gaudi::Property<std::vector<double> > m_resOffsetNJet{this, "NJetTerm", {} ,"Parameters of the NJet term"};  
  Gaudi::Property<std::vector<double> > m_resOffsetNPV{this, "NPVTerm", {} ,"Parameters of the NPV term"};  
  TAxis* m_resOffsetBins =nullptr;
  
  
  Gaudi::Property<bool> m_applyNPVBeamspotCorrection{this, "ApplyNPVBeamspotCorrection", false, "Apply the NPV beamspot correction in MC"}; // only used in ResidualOffsetCorrection  
  NPVBeamspotCorrection * m_npvBeamspotCorr{};

  Gaudi::Property<bool> m_doSequentialResidual{this, "DoSequentialResidual", false, "apply residual correction sequentially"};

  Gaudi::Property<bool> m_doOnlyResidual {this, "OnlyResidual", false, "Apply only the residual correction, without jet area"};

  Gaudi::Property<std::string> m_jetInScale {this, "InScale", "JetConstitScaleMomentum", "Starting jet scale" };
  Gaudi::Property<std::string> m_jetOutScale {this, "OutScale", "JetPileupScaleMomentum", "Ending jet scale" };
  
};

#endif
