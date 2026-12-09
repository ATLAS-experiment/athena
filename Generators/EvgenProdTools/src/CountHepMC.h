/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef XAOD_ANALYSIS

#ifndef EVGENPRODTOOLS_COUNTHEPMC_H
#define EVGENPRODTOOLS_COUNTHEPMC_H

#include "GeneratorModules/GenBase.h"
#include "xAODEventInfo/EventInfo.h"
#include "StoreGate/ReadDecorHandleKey.h"
#include "GaudiKernel/IIncidentListener.h"

#include <cstdint>

/**
 * @brief Count the number of events to pass all algorithms/filters
 *
 * CountHepMC counts the number of events to pass algs in the evgen
 * production chain. It signals to the AthenaEventLoopMgr service
 * when the requested number of events are produced.
 */

class CountHepMC : public GenBase,
                   public virtual IIncidentListener {
public:

  using GenBase::GenBase;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) override;
  virtual StatusCode finalize() override;

  virtual void handle(const Incident& inc) override;

private:

  ServiceHandle< StoreGateSvc > m_metaDataStore{
    "StoreGateSvc/MetaDataStore", name()};
  uint64_t m_nPass{0};
  Gaudi::Property<uint64_t> m_nCount{this, "RequestedOutput", 5000};

  Gaudi::Property<uint64_t> m_firstEv{this, "FirstEvent", 1};
  Gaudi::Property<uint32_t> m_newRunNumber{this, "NewRunNumber", 999999};

  Gaudi::Property<bool> m_corHepMC{this, "CorrectHepMC", false};
  Gaudi::Property<bool> m_corEvtID{this, "CorrectEventID", false};
  Gaudi::Property<bool> m_corRunNumber{this, "CorrectRunNumber", false};
  Gaudi::Property<bool> m_copyRunNumber{this, "CopyRunNumber", true};
  Gaudi::Property<std::string> m_inputKeyName{this, "inputKeyName", "GEN_EVENT"};

  SG::ReadHandleKey<xAOD::EventInfo>  m_inputEvtInfoKey { this, "InputEventInfo",  "TMPEvtInfo", "ReadHandleKey for Input xAOD::EventInfo" };
  SG::WriteHandleKey<xAOD::EventInfo> m_outputEvtInfoKey{ this, "OutputEventInfo", "EventInfo", "WriteHandleKey for Output xAOD::EventInfo" };

  SG::ReadDecorHandleKey<xAOD::EventInfo> m_mcWeightsKey {this, "mcEventWeightsKey", m_inputEvtInfoKey, "mcEventWeights", "Decoration for MC Event Weights"};

};


#endif

#endif
