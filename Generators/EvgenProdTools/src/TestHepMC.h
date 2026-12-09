/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef XAOD_ANALYSIS

#ifndef EVGENPRODTOOLS_TESTHEPMC_H
#define EVGENPRODTOOLS_TESTHEPMC_H

#include "GeneratorModules/GenBase.h"
#include "GeneratorModules/GenData.h"
#include "GaudiKernel/ITHistSvc.h"
#include "TFile.h"
#include "TH1.h"
#include "AtlasHepMC/GenEvent.h"
#include "AtlasHepMC/Relatives.h"
#include "TruthUtils/Loops.h"
#include <cmath>

#include <fstream>


/// Filtering algorithm to sanity check HepMC event features.
///
/// The TestHepMC algorithm is used in MC production to ensure that
/// only events with valid final state particles, properly balanced
/// initial-final state momentum and energy, etc. are accepted for
/// further processing. A too-high failure rate results in a warning
/// or algorithm failure to flag up to production that there is a
/// fundamental problem and that the sanity check may be unphysically
/// biasing the resulting events.
///
/// @todo Inherit from GenFilter? It *is* a filter
class TestHepMC : public GenBase {
public:

  TestHepMC(const std::string& name, ISvcLocator* pSvcLocator);
  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);
  StatusCode finalize();

 private:

  Gaudi::Property<int> m_maxloops{this, "MaxLoops", -1}; //< Maximal number of particles allowed in the loops. -1 == any number
  Gaudi::Property<int> m_pdg{this, "PdgToSearch", 15}; //< @todo This test is a bit weirdly specific to taus
  Gaudi::Property<double> m_cm_energy{this, "CmEnergy", -1}; // in MeV, -1 = get from event
  Gaudi::Property<double> m_cme_diff{this, "CmeDifference", 1.}; // MeV
  Gaudi::Property<double> m_energy_diff{this, "EnergyDifference", 1000.}; // MeV
  Gaudi::Property<double> m_max_energy_diff{this, "EnergyDifferenceError", 100000.}; // MeV
  Gaudi::Property<bool> m_dumpEvent{this, "DumpEvent", false};
  Gaudi::Property<bool> m_allowMissingXSec{this, "AllowMissingCrossSection", false};
  Gaudi::Property<double> m_min_dist_trans{this, "MinTransVtxDisp", 0.}; // mm
  Gaudi::Property<double> m_max_dist_trans{this, "MaxTransVtxDisp", 100.}; // mm
  Gaudi::Property<double> m_max_dist{this, "MaxVtxDisp", 1000.}; // mm
  Gaudi::Property<double> m_min_tau{this, "MinTau", 1/300.}; // ns; corresponds to 1mm
  Gaudi::Property<double> m_nonG4_energy_threshold{this, "MaxNonG4Energy", 100.}; //MeV
  Gaudi::Property<double> m_eff_warn_threshold{this, "EffWarnThreshold", 0.99}; // fraction
  Gaudi::Property<double> m_eff_fail_threshold{this, "EffFailThreshold", 0.98}; // fraction
  Gaudi::Property<double> m_tau_eff_threshold{this, "TauEffThreshold", 0.1}; // fraction
  Gaudi::Property<double> m_accur_margin{this, "AccuracyMargin", 0.}; //MeV
  Gaudi::Property<bool> m_doHist{this, "DoHist", false}; //histograming yes/no true/false
  Gaudi::Property<bool> m_beamEnergyTest{this, "BeamEnergyTest", true}; //switching off inactive
  Gaudi::Property<bool> m_vtxNaNTest{this, "VtxNaNTest", true};
  Gaudi::Property<bool> m_vtxDisplacedTest{this, "VtxDisplacedTest", true};
  Gaudi::Property<bool> m_momNaNTest{this, "MomNaNTest", true};
  Gaudi::Property<bool> m_lifeTimeTest{this, "LifeTimeTest", true};
  Gaudi::Property<bool> m_energyG4Test{this, "EnergyG4Test", true};
  Gaudi::Property<bool> m_energyImbalanceTest{this, "EnergyImbalanceTest", true};
  Gaudi::Property<bool> m_momImbalanceTest{this, "MomImbalanceTest", true};
  Gaudi::Property<bool> m_negativeEnergyTest{this, "NegativeEnergyTest", true};
  Gaudi::Property<bool> m_tachyonsTest{this, "TachyonsTest", true};
  Gaudi::Property<bool> m_unstableNoVtxTest{this, "UnstableNoVtxTest", true};
  Gaudi::Property<bool> m_pi0NoVtxTest{this, "Pi0NoVtxTest", true};
  Gaudi::Property<bool> m_undisplacedDaughtersTest{this, "UndisplacedDaughtersTest", true};
  Gaudi::Property<bool> m_unknownPDGIDTest{this, "UknownPDGIDTest", true};

  Gaudi::Property<std::vector<int>> m_vertexStatuses{this, "NoDecayVertexStatuses", {1, 3, 4}};

  int m_nPass;
  int m_nFail;
  int m_noXSECset;

  int m_TotalTaus;
  int m_FastDecayedTau;

  int m_invalidBeamParticlesCheckRate;
  int m_beamParticleswithStatusNotFourCheckRate;
  int m_beamEnergyCheckRate;
  int m_vtxNANandINFCheckRate;
  int m_vtxDisplacedstatuscode12CheckRate;
  int m_vtxDisplacedstatuscodenot12CheckRate;
  int m_vtxDisplacedMoreThan_1m_CheckRate;
  int m_partMomentumNANandINFCheckRate;
  int m_undecayedPi0statuscode12CheckRate;
  int m_unstableNoEndVtxCheckRate;
  int m_negativeEnergyTachyonicCheckRate;
  int m_decayCheckRate;
  int m_undisplacedLLHdaughtersCheckRate;
  int m_nonZeroPhotonMassCheckRate;
  int m_energyBalanceCheckRate;
  int m_momentumBalanceCheckRate;
  int m_negativeEnergyCheckRate;
  int m_tachyonCheckRate;
  int m_stableUnstableNoParentCheckRate;
  int m_unstablePartNoDecayVtxCheckRate;
  int m_undecayedPi0CheckRate;
  int m_Status1ShortLifetime;
  int m_undisplacedDecayDaughtersOfDisplacedVtxCheckRate;
  int m_nonG4_energyCheckRate;
  int m_unknownPDGIDCheckRate;

  Gaudi::Property<std::string> m_paramFile{this, "G4ExtraWhiteFile", "g4_extrawhite.param"};
  // a list of allowed pdgid which however might not follow the official rules
  Gaudi::Property<std::string> m_unknownPDGIDFile{this, "UnknownPDGIDFile", "pdgid_extras.txt"};

  std::vector<int> m_G4pdgID_tab;
  std::vector<int> m_SusyPdgID_tab;
  std::vector<int> m_uknownPDGID_tab;

  /// @todo Can we use the GenAnalysis / AthHistoAlg methods for histo management?
  ServiceHandle<ITHistSvc> m_thistSvc{this, "THistSvc", "THistSvc"};

  TH1F* m_h_energy_dispVtxCheck;
  TH1F* m_h_energy_dispVtxCheck_lt10;
  TH1F* m_h_pdgid_dispVtxCheck;
  TH1F* m_h_status_dispVtxCheck;
  TH1F* m_h_px_dispVtxCheck;
  TH1F* m_h_py_dispVtxCheck;
  TH1F* m_h_pz_dispVtxCheck;
  TH1F* m_h_vx_dispVtxCheck;
  TH1F* m_h_vy_dispVtxCheck;
  TH1F* m_h_vz_dispVtxCheck;
  TH1F* m_h_vxprod_dispVtxCheck;
  TH1F* m_h_vyprod_dispVtxCheck;
  TH1F* m_h_vzprod_dispVtxCheck;
  TH1F* m_h_vtxend_dispVtxCheck;
  TH1F* m_h_vtxprod_dispVtxCheck;

  TH1F* m_h_photon_mass;
  TH1F* m_h_photon_energy;
  TH1F* m_h_photon_e2_p2_e2;

  TH1F* m_h_energyImbalance;
  TH1F* m_h_momentumImbalance_px;
  TH1F* m_h_momentumImbalance_py;
  TH1F* m_h_momentumImbalance_pz;

  TH1F* m_h_beamparticle1_Energy;
  TH1F* m_h_beamparticle2_Energy;
  TH1F* m_h_cmEnergyDiff;

  MC::Loops<HepMC::GenEvent,HepMC::ConstGenParticlePtr,HepMC::ConstGenVertexPtr> m_looper; //!< member to detect loops

  std::shared_ptr<GenData> m_gendata{nullptr};

};


#endif

#endif
