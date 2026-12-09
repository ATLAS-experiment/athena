/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef XAOD_ANALYSIS

#ifndef FIX_HEPMC
#define FIX_HEPMC

#include "GeneratorModules/GenBase.h"
#include "AtlasHepMC/GenParticle.h"
#include "TruthUtils/Loops.h"
#include <set>
#include <memory>


/// @brief A "fix-up" algorithm to correct weird event records
///
/// FixHepMC is run in evgen production, *after* the chain of input,
/// shower, hadronization, and afterburner generators, but before
/// the TestHepMC check algorithm, any analysis algs, and the POOL
/// event stream output. Its job is to "normalise" strange event
/// features to allow greater consistency of MC event record use in
/// ATLAS.
///
/// Examples of its features include removing dummy "padding" particles
/// from event records, stripping parton and EW boson intermediates
/// from hadron/tau decay chains, and ensuring that every event has at
/// least one entry in its event weight vector.
///
class FixHepMC : public GenBase {
public:

  using GenBase::GenBase;
  StatusCode execute(const EventContext& ctx);
  StatusCode finalize();


private:

  /// @name Classifiers for identifying particles to be removed
  //@{
  bool isPID0(const HepMC::ConstGenParticlePtr& p) const;
  bool isNonTransportableInDecayChain(const HepMC::ConstGenParticlePtr& p) const;
  bool isSimpleLoop(const HepMC::ConstGenParticlePtr& p) const;
  bool fromDecay(const HepMC::ConstGenParticlePtr& p, std::shared_ptr<std::set<int> >& storage) const;
  //@}

  /// @name Config properties
  //@{
  Gaudi::Property<bool> m_killLoops{this, "KillLoops", true, "Remove particles in loops?"};
  Gaudi::Property<bool> m_killPDG0{this, "KillPDG0", true, "Remove particles with PDG ID 0?"};
  Gaudi::Property<bool> m_cleanDecays{this, "CleanDecays", true, "Clean decay chains from non-propagating particles?"};
  Gaudi::Property<bool> m_purgeUnstableWithoutEndVtx{this, "PurgeUnstableWithoutEndVtx", false, "Remove unstable particles without decay vertex?"};
  Gaudi::Property<bool> m_ignoreSemiDisconnected{this, "IgnoreSemiDisconnected", false, "Ignore semi-disconnected particles (normal in Sherpa)"};
  Gaudi::Property<std::string> m_forced_momentum{this, "forced_momentum", "MEV", "Forced momentum unit"};
  Gaudi::Property<std::string> m_forced_length{this, "forced_length", "MM", "Forced length unit"};
  Gaudi::Property<bool> m_unitsFix{this, "ApplyUnitsFix", true, "Attempt to identify momentum units problems and fix them"};
  Gaudi::Property<bool> m_setHasCycles{this, "SetHasCycles", false, "Note hat this event has cycles (loops)"};
  //@}

  /// @name Cleaned-particle counters
  //@{
  long m_loopKilled{0};
  long m_pdg0Killed{0};
  long m_decayCleaned{0};
  long m_unstablePurged{0};
  long m_totalSeen{0};
  long m_replacedPIDs{0};
  //@}
   
  Gaudi::Property<std::map<int,int>> m_pidmap{this, "PIDmap", {}, "Map of PDG IDs to replace"}; //!< map of pids to change.
  std::map<int,int> m_replacedpid_counts; //!< map of counters of replacements.


  MC::Loops<HepMC::GenEvent,HepMC::ConstGenParticlePtr,HepMC::ConstGenVertexPtr> m_looper; //!< member to detect loops


};


#endif

#endif
