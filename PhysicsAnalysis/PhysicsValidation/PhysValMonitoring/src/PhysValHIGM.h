/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef PHYSVALMONITORING_PHYSVALHIGM_H
#define PHYSVALMONITORING_PHYSVALHIGM_H 1

#include "GaudiKernel/ToolHandle.h"
#include "Gaudi/Property.h"
#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "AthenaMonitoringKernel/GenericMonitoringTool.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/ReadDecorHandleKey.h"

#include "xAODEventInfo/EventInfo.h"


#include <string>

class PhysValHIGM : public AthReentrantAlgorithm {
public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;
  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

private:
  ToolHandle<GenericMonitoringTool> m_HIMonTool{this, "HIMonTool", ""};

  SG::ReadHandleKey<xAOD::EventInfo> m_eventInfoKey{this, "EventInfo", "EventInfo"};

  SG::ReadDecorHandleKey<xAOD::EventInfo> m_fcalEtAKey{
    this, "FCalEtAKey", "EventInfo.FCalEtA", "FCal transverse energy in the A side"};
  SG::ReadDecorHandleKey<xAOD::EventInfo> m_fcalEtCKey{
    this, "FCalEtCKey", "EventInfo.FCalEtC", "FCal transverse energy in the C side"};

  void fill(const xAOD::EventInfo& evt, const EventContext& ctx) const;

};


#endif
