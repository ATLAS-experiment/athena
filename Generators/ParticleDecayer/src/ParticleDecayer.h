/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef GENERATORMODULES_PARTICLEDECAYER_H
#define GENERATORMODULES_PARTICLEDECAYER_H

#include "GeneratorModules/GenModule.h" //inheritance
#include "GeneratorModules/GenData.h" //inheritance
#include "CLHEP/Vector/LorentzVector.h" //member
#include "AtlasHepMC/GenEvent.h" //typedef
#include "AtlasHepMC/GenVertex.h" //typedef for GenVertexPtr
#include "AtlasHepMC/SimpleVector.h" //typedef for FourVector
#include "AtlasHepMC/GenParticle.h" //typedef for GenParticlePtr
#include "TruthUtils/HepMCHelpers.h"
#include <vector>


namespace CLHEP{
  class HepRandomEngine;
}



class ParticleDecayer: public GenModule {

 public:
  
  using GenModule::GenModule;

  ~ParticleDecayer() = default;
  
  StatusCode genInitialize();
  StatusCode fillEvt(HepMC::GenEvent*);
  
 private:

  //name of the MC truth container  
  Gaudi::Property<std::string> m_truthParticleContainerName{this, "McEventCollection", "GEN_EVENT"};
  // LeptonJet type: 1 = one dark photon per LeptonJet, 2 = two dark pjotons per LeptonJet
  Gaudi::Property<int> m_LJType{this, "LJType", 1};
  //new PDG ID of the scalar 
  Gaudi::Property<int> m_scalarPDGID{this, "ScalarPDGID", 0};
  //new mass of the scalar in MeV
  Gaudi::Property<double> m_scalarMass{this, "ScalarMass", 0.};
  //new mass of the dark photon in MeV (default 400 MeV)
  Gaudi::Property<double> m_particleMass{this, "ParticleMass", 400};
  //PDG ID of the dark photon (geantino)
  Gaudi::Property<int> m_particleID{this, "ParticleID", MC::GEANTINO0};
  //ctau of the dark photon in mm (default prompt)
  Gaudi::Property<double> m_particleLifeTime{this, "ParticleLifeTime", 0};
  //new PDG_ID of the dark photon (default 700022)
  Gaudi::Property<int> m_particlePDGID{this, "ParticlePDGID", 700022};
  //polarization of the dark photon (default 0 : isotropic decay, -1 : transverse, 1 : longitudinal)
  Gaudi::Property<int> m_particlePolarization{this, "ParticlePolarization", 0};
  //opposite polarization switch in case of LJType == 2 (two dark photons)
  Gaudi::Property<bool> m_oppositePolarization{this, "OppositePolarization", false};
  ////selection of the decay mode of the dark photon 
  //BR of dark photon decay to electrons
  Gaudi::Property<double> m_BRElectron{this, "DecayBRElectrons", 1.};
  //BR of dark photon decay to muons 
  Gaudi::Property<double> m_BRMuon{this, "DecayBRMuons", 0.};
  //BR of dark photon decay to pions 
  Gaudi::Property<double> m_BRPion{this, "DecayBRPions", 0.};

  //Choose between the different types of displaced decays
  Gaudi::Property<bool>   m_doUniformDecay{this, "DoUniformDecay", false};
  Gaudi::Property<bool>   m_doExponentialDecay{this, "DoExponentialDecay", true};
  Gaudi::Property<bool>   m_expDecayDoVariableLifetime{this, "ExpDecayDoVariableLifetime", false};
  Gaudi::Property<double> m_expDecayFractionToKeep{this, "ExpDecayPercentageToKeep", 0.8};
  Gaudi::Property<bool>   m_expDecayDoTruncateLongDecays{this, "ExpDecayDoTruncateLongDecays", false};
  Gaudi::Property<bool>   m_decayOnlyStable{this, "DecayOnlyStable", false};

  //Dimensions within which to decay in case of non-prompt events
  Gaudi::Property<double> m_barrelRadius{this, "BarrelRadius", 10.e3};  // outer limit for decay radius
  Gaudi::Property<double> m_endCapDistance{this, "EndCapDistance", 15.e3};  // outer limit along z for decays in endcap
  Gaudi::Property<double> m_thetaEndCapBarrel{this, "ThetaEndCapBarrel", 0.439067982};  // theta if where to switch between barrel and endcap (default: eta = 1.5)

  std::unique_ptr<GenData> m_gendata{nullptr};

  void       addParticle   (HepMC::GenVertexPtr, int pdg, HepMC::FourVector, int statusCode); //add particles to the evgen file

  double rnd_ExpLifetime(CLHEP::HepRandomEngine* engine, double ct);
  double rnd_DoubleRange(CLHEP::HepRandomEngine* engine, double a, double b);
  double cosgen(CLHEP::HepRandomEngine* engine, int itype);

  StatusCode DFTwoBodyDecay( CLHEP::HepRandomEngine* engine, HepMC::GenParticlePtr, int );
  StatusCode setDecayPosition ( CLHEP::HepRandomEngine* engine, HepMC::GenParticlePtr, HepMC::GenEvent*, bool doScalarDecay=false );
  StatusCode changeMass( HepMC::GenParticlePtr, double );
  StatusCode getDecayProducts( CLHEP::HepRandomEngine* engine, CLHEP::HepLorentzVector, double, std::vector<CLHEP::HepLorentzVector>&, int decayType = 0);

  //four momentum of the dark photon
  CLHEP::HepLorentzVector m_boostLV;
  //production vertex of the dark photon/scalar
  CLHEP::HepLorentzVector m_posLV;  
  //decay vertex of the first dark photon
  CLHEP::HepLorentzVector m_posLV1;  
  //decay vertex of the second dark photon
  CLHEP::HepLorentzVector m_posLV2;  
  //counter
  int m_eventCounter{};  
};

#endif
