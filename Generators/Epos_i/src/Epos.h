/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef GENERATORMODULESEPOS_H
#define GENERATORMODULESEPOS_H

#include "GeneratorModules/GenModule.h"
#include <sys/types.h>

#include "CRMC.h"
/**
@class Epos
@brief This code is used to get an Epos Monte Carlo event.

  genInitialize() is used to read parameters
  callGenerator() makes the event
  genFinalize() writes log files etc
  fillEvt(GeneratorEvent* evt) passes the event to HepMC

  The output will be stored in the transient event store so it can be
  passed to the simulation.

@author Sami Kama
  Adapted from Ian Hinchliffe's code
*/

class Epos: public GenModule {
public:
    Epos(const std::string& name, ISvcLocator* pSvcLocator);
    virtual ~Epos() = default;

    virtual StatusCode genInitialize();
    virtual StatusCode callGenerator();
    virtual StatusCode genFinalize();
    virtual StatusCode fillEvt(HepMC::GenEvent* evt);

protected:
    // The interface
    CRMCinterface* m_interface{nullptr};
    // event counter
    int m_events{0}; // current event number (counted by interface)
    int m_ievent{0}; //event counter in Epos
    int m_iout{0}; //output type

    // setable properties
    Gaudi::Property<double> m_beamMomentum{this, "BeamMomentum", -6500.0}; // GeV
    Gaudi::Property<double> m_targetMomentum{this, "TargetMomentum", 6500.0};
    Gaudi::Property<int> m_model{this, "Model", 7}; // 0=EPOS 1.99 LHC, 1=EPOS 1.99
    Gaudi::Property<int> m_primaryParticle{this, "PrimaryParticle", 1}; // 1=p, 12=C, 120=pi+, 207=Pb
    Gaudi::Property<int> m_targetParticle{this, "TargetParticle", 1};
    Gaudi::Property<std::string> m_paramFile{this, "ParamFile", "crmc.param"};
    Gaudi::Property<std::string> m_lheout{this, "LheFile", "epos.lhe"};
    Gaudi::Property<int> m_itab{this, "TabCreate", 0};
    Gaudi::Property<int> m_ilheout{this, "LheOutput", 0};
    Gaudi::Property<int> m_nEvents{this, "nEvents", 5500};
    Gaudi::Property<double> m_degymx{this, "maxCMEnergy", 13000.0}; // maximum center-of-mass energy which will be call in the run [GeV]

    //Gen_tf run args.
    IntegerProperty m_dsid{this, "Dsid", 999999};

    // max number of particles MUST BE EQUAL TO THE NUMBER SET IN crmc-aaa.f! (it is max. number allowed by HepMC2.6 now)
// static const size_t kMaxParticles = HEPEVT_EntriesAllocation;
//  static const size_t kMaxParticles = HEPEVT_SIZE_REPLACE;
    inline static const size_t kMaxParticles {10000};
    std::vector<int>   m_partID;
    std::vector<double> m_partPx;
    std::vector<double> m_partPy;
    std::vector<double> m_partPz;
    std::vector<double> m_partEnergy;
    std::vector<double> m_partMass;
    std::vector<int>   m_partStat;

    std::vector<long int> m_seeds;
};

#endif

