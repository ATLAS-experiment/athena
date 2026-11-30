/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


/** @file InDetGlobalLRTMonAlg.h
 * Implementation of inner detector global track monitoring tool
 *
 *@author
 * Leonid Serkin <lserkin@cern.ch> @n
 * 
 * based on InDetGlobalLRTMonTool.h 
 * 
 ****************************************************************************/

#ifndef InDetGlobalLRTMonAlg_H
#define InDetGlobalLRTMonAlg_H

#include "AthenaMonitoring/AthMonitorAlgorithm.h"
#include "AthenaMonitoringKernel/Monitored.h"

#include "GaudiKernel/EventContext.h"

#include "PixelGeoModel/IIBLParameterSvc.h"

#include "StoreGate/ReadHandleKey.h"

//------------TrackMon------------
#include "InDetTrackSelectionTool/IInDetTrackSelectionTool.h"

#include "xAODTracking/TrackParticleContainer.h"

//Standard c++
#include <string>
#include <memory>



//------------------------------

namespace InDet {
  class IInDetTrackSelectionTool;
}


class InDetGlobalLRTMonAlg : public AthMonitorAlgorithm {
  
 public:
  
  using AthMonitorAlgorithm::AthMonitorAlgorithm;
  virtual ~InDetGlobalLRTMonAlg();
  virtual StatusCode initialize() override;
  virtual StatusCode fillHistograms( const EventContext& ctx ) const override;
  std::string findComponentString(int bec, int ld) const;
  
 private:
  
  ToolHandle <InDet::IInDetTrackSelectionTool> m_trackSelTool{this, "TrackSelectionTool", "InDet::InDetTrackSelectionTool/TrackSelectionTool"}; // baseline

  SG::ReadHandleKey<xAOD::TrackParticleContainer> m_trackParticleName{this, "TrackParticleContainerName", "InDetLargeD0TrackParticles","TrackParticle Collection for Global Monitoring"};

  ServiceHandle <IIBLParameterSvc> m_IBLParameterSvc{"IBLParameterSvc", name()};

  BooleanProperty m_doIBL{this, "DoIBL", true, "IBL present?"};
  
};
#endif
