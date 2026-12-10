/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef RIVET_I_H
#define RIVET_I_H

#include "AthenaBaseComps/AthAlgorithm.h"
#include "CxxUtils/checker_macros.h"
#include "xAODEventInfo/EventInfo.h"
#include "GaudiKernel/ToolHandle.h"
#include "GenInterfaces/IxAODtoHepMCTool.h"

#include "Rivet/AnalysisHandler.hh"

#include "AtlasHepMC/GenEvent.h"

#include <vector>
#include <string>
#include <memory>

class ISvcLocator;
class IxAODtoHepMCTool;
//class ITHistSvc;


/// Interface to the Rivet analysis package
/// @author James Monk <jmonk@cern.ch>
/// @author Andy Buckley <andy.buckley@cern.ch>
/// @author Christian Gutschow <chris.g@cern.ch>
class Rivet_i : public AthAlgorithm {
public:

  /// Standard algorithm constructor
  using AthAlgorithm::AthAlgorithm;

  /// @brief Initialise the Rivet interface and Athena services.
  ///
  /// Pass a list of analyses to the Rivet AnalysisHandler, which dynamically
  /// loads the necessary libraries (including user-written analyses).
  virtual StatusCode initialize ATLAS_NOT_THREAD_SAFE () override;

  /// Run the Rivet analyses on one event, which is retrieved from StoreGate.
  virtual StatusCode execute(const EventContext& ctx) override;

  /// Finalise each analysis and commit the plots to the YODA tree and the
  /// THistSvc ROOT tree.
  virtual StatusCode finalize() override;


private:

  // Check and potentially modify events for correct units, beam particles, ...
  std::unique_ptr<HepMC::GenEvent> checkEvent(const HepMC::GenEvent& event, const EventContext& ctx);

  // Utility method to convert units of the event
  void MeV2GeV(HepMC::GenEvent& event);

  /// A pointer to the THistSvc
  //ServiceHandle<ITHistSvc> m_histSvc;

  /// The stream name for storing the output plots under (default "/Rivet")
  Gaudi::Property<std::string> m_stream{this, "Stream", "/Rivet"};

  /// The base file name to write results to.
  Gaudi::Property<std::string> m_file{this, "HistoFile", "Rivet.yoda.gz"};

  //specify a pre-existing yoda file to initialize from
  Gaudi::Property<std::string> m_preload{this, "HistoPreload", ""};

  /// @brief The analysis plugin search path
  ///
  /// This will be used to internally set RIVET_ANALYSIS_PATH, if not already set in the environment.
  Gaudi::Property<std::string> m_anapath{this, "AnalysisPath", ""};

  /// @brief Whether to avoid the beam consistency checks
  ///
  /// Default is false: checks will be made to ensure that the supplied
  /// events have beams of the sort that the analysis was written to expect.
  Gaudi::Property<bool> m_ignorebeams{this, "IgnoreBeamCheck", false};

  /// @brief Do we need to convert xAOD::Truth back to HepMC::GenEvemt?
  ///
  /// Default is false: assume user runs on EVNT files
  bool m_needsConversion{false};

  /// Flag to insert beam protons when they are unavailable in the event
  Gaudi::Property<bool> m_patchBeams{this, "AddMissingBeamParticles", false};

  /// A tool to convert xAOD::Truth to HepMC::GenEvent
  ToolHandle<IxAODtoHepMCTool> m_xAODtoHepMCTool{this, "HepMCTool", "xAODtoHepMCTool"};

  /// @brief Will we convert Rivet's internal histo format into a ROOT histo for streaming with THistSvc?
  ///
  /// The default is yes
  /// Currently (03.01.12) there is no conversion for 2D distributions, in which case you
  /// want to set this to False
  Gaudi::Property<bool> m_doRootHistos{this, "DoRootHistos", false};

  /// The name of the run (prepended to plot paths).
  Gaudi::Property<std::string> m_runname{this, "RunName", ""};

  /// The GenEvent StoreGate key (default "GEN_EVENT")
  Gaudi::Property<std::string> m_genEventKey{this, "McEventKey", "GEN_EVENT"};

  /// A Rivet analysis handler
  Rivet::AnalysisHandler* m_analysisHandler{nullptr};

  /// A list of names of the analyses to run (set from the job properties)
  Gaudi::Property<std::vector<std::string>> m_analysisNames{this, "Analyses", {}};

  /// The cross section for this run of events, set from the job properties.
  Gaudi::Property<double> m_crossSection{this, "CrossSection", 0.0};

  /// The uncertainity of the cross section for this run of events, set from the job properties.
  Gaudi::Property<double> m_crossSection_uncert{this, "CrossSectionUncertainty", 0.0};

  /// Flag to determine whether Rivet init has already happened (in execute())
  bool m_init{false};

  /// Skip variation weights and only run nominal
  Gaudi::Property<bool> m_skipweights{this, "SkipWeights", false};

  /// String of weight names (or regex) to select multiweights
  Gaudi::Property<std::string> m_matchWeights{this, "MatchWeights", ""};

  /// String of weight names (or regex) to veto multiweights
  Gaudi::Property<std::string> m_unmatchWeights{this, "UnmatchWeights", ""};

  /// String to specify non-standard nominal weight
  Gaudi::Property<std::string> m_nominalWeightName{this, "NominalWeightName", ""};

  ///Weight cap to set allowed maximum for weights
  Gaudi::Property<double> m_weightcap{this, "WeightCap", -1.0};

  SG::ReadHandleKey<xAOD::EventInfo> m_evtInfoKey{this
      , "EventInfo"
      , "EventInfo"
      , "ReadHandleKey for xAOD::EventInfo" };
};

#endif
