/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef GENERATOR_PYTHIA8B_H
#define GENERATOR_PYTHIA8B_H

#include "Pythia8_i/Pythia8_i.h"
#include "Pythia8/UserHooks.h"
/**
 *  Authors: James Catmore and Maria Smizanska
 *  James.Catmore@cern.ch / Maria.Smizanska@cern.ch
 *  Inherits from Pythia8_i by James Monk
 **/

class Pythia8B_i: public Pythia8_i {
    
public:
    Pythia8B_i(const std::string &name, ISvcLocator *pSvcLocator);
    
    ~Pythia8B_i();
    
    virtual StatusCode genInitialize();
    virtual StatusCode genuserInitialize();
    virtual StatusCode callGenerator();
    virtual StatusCode genFinalize();
    virtual StatusCode fillEvt(HepMC::GenEvent*);
    
    bool leptonSelect(Pythia8::Event&, const std::vector<double>&, double, const std::vector<int>&, int, double, bool);
    bool cleanUndecayed(Pythia8::Event&, const std::vector<int>&);
    bool pairProperties(Pythia8::Event&, const std::vector<int>&, double, bool);
    void descendThroughDecay(Pythia8::Event&, std::vector<Pythia8::Particle>&, int) const;
    std::vector<int> getCodes(const std::vector<Pythia8::Particle>&) const;
    bool compare(std::vector<int>, std::vector<int>) const;
    bool passesPTCuts(const std::vector<Pythia8::Particle>&) const;
    bool passesEtaCuts(const std::vector<Pythia8::Particle>&) const;
    bool signalAccept(Pythia8::Event&, const std::vector<int>&, unsigned int) const;
    bool userSelection(Pythia8::Event&, const std::string &, const std::vector<double>&);
    void printSignalSelections(const std::vector<int>&,const std::vector<double>&, const std::vector<double>&, unsigned int) const;
    
  static CLHEP::HepRandomEngine* p_rndmEngine;
    
private:
    
    Gaudi::Property<unsigned int> m_had{this, "NHadronizationLoops", 1};
    Gaudi::Property<unsigned int> m_dec{this, "NDecayLoops", 1};
    Gaudi::Property<int> m_trigCode{this, "TriggerPDGCode", 0, "0 = no selection applied"};
    Gaudi::Property<unsigned int> m_nSignalRequired{this, "NumberOfSignalsRequiredPerEvent", 1};
    Gaudi::Property<std::vector<int>> m_bcodes{this, "BPDGCodes", {}};
    Gaudi::Property<std::vector<int>> m_sigCodes{this, "SignalPDGCodes", {}};
    Gaudi::Property<std::vector<int>> m_cutCount{this, "MinimumCountPerCut", {}};
    Gaudi::Property<std::vector<double>> m_trigPtCut{this, "TriggerStatePtCut", {}};
    Gaudi::Property<std::vector<double>> m_sigPtCuts{this, "SignalPtCuts", {}};
    Gaudi::Property<std::vector<double>> m_sigEtaCuts{this, "SignalEtaCuts", {}};
    int m_totalPythiaCalls,m_totalBQuark, m_totalCQuark, m_totalBBarQuark, m_totalCBarQuark, m_totalClone, m_passingTriggerCuts, m_internal_event_number, m_totalHard, m_atLeastOneAcc;
    std::map<int,int> m_speciesCount;
    std::vector<long int> m_seeds;
    Gaudi::Property<bool> m_and{this, "RequireBothQuarksPassCuts", false};
    Gaudi::Property<bool> m_oppCharges{this, "TriggerOppositeCharges", false};
    Gaudi::Property<bool> m_vetoDoubleB{this, "VetoDoubleBEvents", true};
    Gaudi::Property<bool> m_vetoDoubleC{this, "VetoDoubleCEvents", true};
    Gaudi::Property<bool> m_selectBQuarks{this, "SelectBQuarks", true};
    Gaudi::Property<bool> m_selectCQuarks{this, "SelectCQuarks", false};
    Gaudi::Property<double> m_qPtCut{this, "QuarkPtCut", 0.0};
    Gaudi::Property<double> m_aqPtCut{this, "AntiQuarkPtCut", 0.0};
    Gaudi::Property<double> m_qEtaCut{this, "QuarkEtaCut", 102.5};
    Gaudi::Property<double> m_aqEtaCut{this, "AntiQuarkEtaCut", 102.5};
    Gaudi::Property<double> m_invMass{this, "TriggerInvariantMassCut", 0.0};
    Gaudi::Property<double> m_trigEtaCut{this, "TriggerStateEtaCut", 2.5};
    Gaudi::Property<std::string> m_userString{this, "UserSelection", "NONE"};
    Gaudi::Property<std::vector<double>> m_userVar{this, "UserSelectionVariables", {}};
    std::vector<Pythia8::Event> m_BEventBuffer;
    std::vector<int> m_internalEventNumbers;
    Gaudi::Property<bool> m_doSuppressSmallPT{this, "SuppressSmallPT", false};
    Pythia8::SuppressSmallPT *m_SuppressSmallPT;
    unsigned int m_failureCount;

};

#endif
