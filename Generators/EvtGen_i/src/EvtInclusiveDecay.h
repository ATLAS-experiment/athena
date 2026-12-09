/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

//*****************************************************************************
//
// Generators/EvtGen_i/EvtInclusiveDecay.h
//
// EvtInclusiveDecay is a TopAlg that takes HepMC events from StoreGate and
// generates particle decays using EvtGen. Depending on job options either all or
// only a subset of the particles which have decays defined in the EvtGen
// decay files will be handed to EvtGen. Both undecayed particles and particles
// with an existing decay tree can be handled (in the latter case,
// EvtInclusiveDecay will remove the existing decay tree).
//
// Written in February 2006 by Juerg Beringer, based in part on the existing
// EvtDecay module.
//
//*****************************************************************************

#ifndef GENERATORMODULESEVTDECAYINCLUSIVE_H
#define GENERATORMODULESEVTDECAYINCLUSIVE_H

#include "AtlasHepMC/GenEvent.h"
#include "AtlasHepMC/GenParticle.h"


#include "EvtGenBase/EvtParticle.hh"
#include "EvtGen/EvtGen.hh"
#include "EvtGenBase/EvtRandomEngine.hh"

#include "GeneratorModules/GenBase.h"
#include "GaudiKernel/ISvcLocator.h"

#include "AthenaKernel/IAthRNGSvc.h"
#include "GeneratorObjects/McEventCollection.h"

namespace CLHEP {
  class HepRandomEngine;
};

class EvtInclusiveAtRndmGen : public EvtRandomEngine {
public:
  EvtInclusiveAtRndmGen(CLHEP::HepRandomEngine* engine);
  virtual ~EvtInclusiveAtRndmGen() = default;
  double random();
  CLHEP::HepRandomEngine* getEngine() { return m_engine; }
private:
  CLHEP::HepRandomEngine* m_engine{};
};



class EvtInclusiveDecay:public GenBase {

public:
  using GenBase::GenBase;
  virtual ~EvtInclusiveDecay();

  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);
  StatusCode finalize();
  std::string xmlpath(void);
  struct ParticleIdCompare {bool operator()(const HepMC::GenParticlePtr& a,const HepMC::GenParticlePtr& b) const {return (a)&&(b)&&(a->momentum().e() < b->momentum().e());}};
private:

  /// @name Features for derived classes to use internally
  //@{
  void reseedRandomEngine(const std::string& streamName, const EventContext& ctx);
  CLHEP::HepRandomEngine* getRandomEngine(const std::string& streamName, unsigned long int randomSeedOffset, const EventContext& ctx) const;
  CLHEP::HepRandomEngine* getRandomEngineDuringInitialize(const std::string& streamName, unsigned long int randomSeedOffset, unsigned int conditionsRun=1, unsigned int lbn=1) const;
  //@}

  StatusCode traverseDecayTree(HepMC::GenParticlePtr p,
                               bool isToBeRemoved,
                               std::set<HepMC::GenVertexPtr>& visited,
                               std::set<HepMC::GenParticlePtr,ParticleIdCompare>& toBeDecayed);
  void removeDecayTree(HepMC::GenEvent* hepMC, HepMC::GenParticlePtr p);
  void decayParticle(HepMC::GenEvent* hepMC, HepMC::GenParticlePtr p);
  void addEvtGenDecayTree(HepMC::GenEvent* hepMC, HepMC::GenParticlePtr part, EvtParticle* evtPart, EvtVector4R treeStart, double momentumScaleFactor = 1.0);

  bool isToBeDecayed(HepMC::ConstGenParticlePtr p, bool doCrossChecks);
  bool isDefaultB(const int pId) const;

  bool passesUserSelection(HepMC::GenEvent* hepMC);
  double invMass(HepMC::ConstGenParticlePtr p1, HepMC::ConstGenParticlePtr p2);

  // Utility functions to print HepMC record for debugging with optional
  // coloring by status code and highlighting of particles in a specific list
  void printHepMC(HepMC::GenEvent* hepMC, std::set<HepMC::GenParticlePtr,ParticleIdCompare>* particleSet = nullptr);
  unsigned int printTree(HepMC::GenParticlePtr p, std::set<HepMC::GenVertexPtr>& visited, int level, std::set<HepMC::GenParticlePtr,ParticleIdCompare>* particleSet = nullptr);
  std::string pdgName(HepMC::ConstGenParticlePtr p, bool statusHighlighting = false, std::set<HepMC::GenParticlePtr,ParticleIdCompare>* particleSet = nullptr);

  // Random number service
  ServiceHandle<IAthRNGSvc> m_rndmSvc{this, "RndmSvc", "AthRNGSvc"};

  //Gen_tf run args.
  IntegerProperty m_dsid{this, "Dsid", 999999};

  /// Seed for random number engine
  IntegerProperty m_randomSeedOffset{this, "RandomSeed", 1234567, "Random seed offset for the built-in random engine"}; // FIXME make this into an unsigned long int?

  // EvtGen interface
  EvtInclusiveAtRndmGen*  m_evtAtRndmGen{};
  EvtGen*                 m_myEvtGen{};

  // jobOption params
  Gaudi::Property<std::string> m_pdtFile{this, "pdtFile", "inclusive.pdt"};
  Gaudi::Property<std::string> m_decayFile{this, "decayFile", "2014inclusive.dec"};
  Gaudi::Property<std::string> m_userDecayFile{this, "userDecayFile", ""};
  Gaudi::Property<std::string> m_randomStreamName{this, "randomStreamName", "EVTGEN"};
  Gaudi::Property<std::string> m_inputKeyName{this, "inputKeyName", "GEN_EVENT"};
  Gaudi::Property<std::string> m_outputKeyName{this, "outputKeyName", "GEN_EVENT_EVTGEN"};

  Gaudi::Property<bool> m_readExisting{this, "readExisting", false};
  // Largest particle barcode and lowest vertex barcode of the event, with readExisting
  int m_maxParticleBarcode = 0;
  int m_minVertexBarcode = 0;
  Gaudi::Property<bool> m_prohibitFinalStateDecay{this, "prohibitFinalStateDecay", false};
  Gaudi::Property<bool> m_prohibitReDecay{this, "prohibitReDecay", false};
  Gaudi::Property<bool> m_prohibitUnDecay{this, "prohibitUnDecay", true};
  Gaudi::Property<bool> m_prohibitRemoveSelfDecay{this, "prohibitRemoveSelfDecay", false};
  // We have decided to blacklist Tau decays because we are not sure whether the polarization
  // would be properly passed to EvtGen
  Gaudi::Property<std::vector<int>> m_blackList{this, "blackList", {15}};
  std::set<int> m_blackListSet;   // filed from m_blackList for speed optimization

  Gaudi::Property<bool> m_allowAllKnownDecays{this, "allowAllKnownDecays", true};
  Gaudi::Property<bool> m_allowDefaultBDecays{this, "allowDefaultBDecays", true};
  Gaudi::Property<std::vector<int>> m_whiteList{this, "whiteList", {}};
  std::set<int> m_whiteListSet;   // filed from m_whilteList for speed optimization

  Gaudi::Property<bool> m_printHepMCBeforeEvtGen{this, "printHepMCBeforeEvtGen", false};
  Gaudi::Property<bool> m_printHepMCAfterEvtGen{this, "printHepMCAfterEvtGen", false};
  Gaudi::Property<bool> m_printHepMCHighlighted{this, "printHepMCHighlighted", true};
  Gaudi::Property<bool> m_printHepMCHighLightTopLevelDecays{this, "printHepMCHighLightTopLevelDecays", true};

  Gaudi::Property<bool> m_checkDecayTree{this, "checkDecayTree", false};
  Gaudi::Property<bool> m_checkDecayChannels{this, "checkDecayChannels", false};
  std::map<int,long> m_noDecayChannels;

  int m_nRepeatedDecays{0};

  Gaudi::Property<int> m_maxNRepeatedDecays{this, "maxNRepeatedDecays", 1};

  Gaudi::Property<bool> m_applyUserSelection{this, "applyUserSelection", false};
  Gaudi::Property<bool> m_userSelRequireOppositeSignedMu{this, "userSelRequireOppositeSignedMu", true};
  Gaudi::Property<double> m_userSelMu1MinPt{this, "userSelMu1MinPt", 0.};
  Gaudi::Property<double> m_userSelMu2MinPt{this, "userSelMu2MinPt", 0.};
  Gaudi::Property<double> m_userSelMu1MaxEta{this, "userSelMu1MaxEta", 102.5};
  Gaudi::Property<double> m_userSelMu2MaxEta{this, "userSelMu2MaxEta", 102.5};
  Gaudi::Property<double> m_userSelMinDimuMass{this, "userSelMinDimuMass", 0.};
  Gaudi::Property<double> m_userSelMaxDimuMass{this, "userSelMaxDimuMass", -1.}; // set to negative to not apply cut
  Gaudi::Property<bool> m_isfHerwig{this, "isfHerwig", false};
  Gaudi::Property<bool> m_setVMtransversePol{this, "setVMtransversePol", false};
};

#endif
