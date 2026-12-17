/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "PhysValHIGM.h"
#include "AthenaMonitoringKernel/Monitored.h"
#include "StoreGate/ReadDecorHandle.h"

#include "xAODBase/IParticle.h"

#include "CLHEP/Units/SystemOfUnits.h"
using CLHEP::GeV;

StatusCode PhysValHIGM::initialize()
{
  ATH_CHECK(m_HIMonTool.retrieve());
  ATH_CHECK(m_eventInfoKey.initialize());

  ATH_CHECK(m_fcalEtAKey.initialize());
  ATH_CHECK(m_fcalEtCKey.initialize());

  return StatusCode::SUCCESS;
}


StatusCode PhysValHIGM::execute(const EventContext& ctx) const {
  SG::ReadHandle<xAOD::EventInfo> eventInfo(m_eventInfoKey, ctx);
  fill(*eventInfo, ctx);
  
  return StatusCode::SUCCESS;
}


void PhysValHIGM::fill(const xAOD::EventInfo& evt,
                       const EventContext& ctx) const {
  
  SG::ReadDecorHandle<xAOD::EventInfo, float> accFCalEtA(m_fcalEtAKey, ctx);
  SG::ReadDecorHandle<xAOD::EventInfo, float> accFCalEtC(m_fcalEtCKey, ctx);

  auto FCalEt = Monitored::Scalar<float>
    ("FCalEt", accFCalEtA(evt)+accFCalEtC(evt));
  auto FCalEtA = Monitored::Scalar<float>
    ("FCalEtA", accFCalEtA(evt));
  auto FCalEtC = Monitored::Scalar<float>
    ("FCalEtC", accFCalEtC(evt));

  auto mon = Monitored::Group(m_HIMonTool, FCalEtA, FCalEtC, FCalEt);
}
