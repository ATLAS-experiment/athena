/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "GaudiKernel/ServiceHandle.h"
#include "TrkTrack/TrackCollection.h"
#include "IInDetCosmicsEventPhaseTool.h"
#include "StoreGate/ReadHandleKeyArray.h"
#include "StoreGate/WriteHandleKey.h"
#include "CommissionEvent/ComTime.h"
#include "TrkToolInterfaces/ITrackSummaryTool.h"
#include <string>

/////////////////////////////////////////////////////////////////////////////
//class TrackCollection;
class ITRT_CalDbTool ;

namespace InDet 
{
  class IInDetCosmicsEventPhaseTool;
}

namespace InDet
{
  class InDetCosmicsEventPhase:public AthAlgorithm 
    {
    public:
      using AthAlgorithm::AthAlgorithm;
      StatusCode initialize();
      StatusCode execute(const EventContext& ctx);
      StatusCode finalize();
      StatusCode storePhase();
      
    private:
      double	m_phase = 0.0;

      SG::ReadHandleKeyArray<TrackCollection>	m_readKey_tracks 	{this, "InputTracksNames"	,{"Tracks"}, "Tracks to extract event phase" };
      SG::WriteHandleKey<ComTime> 		m_writeKey_TRTPhase	{this, "EventPhaseName"		,"TRT_Phase", "TRT Event Phase name to store" };

      ToolHandle<ITRT_CalDbTool>       m_caldbtool{this, "TRTCalDbTool", "TRT_CalDbTool"};//!< TRT Calibration DB tool
      PublicToolHandle<Trk::ITrackSummaryTool> m_trackSumTool{this, "TrackSummaryTool", ""}; //<! Track summary tool
      PublicToolHandle<InDet::IInDetCosmicsEventPhaseTool> m_eventPhaseTool{this, "EventPhaseTool", ""}; //<! Cosmics Event Phase tool
    };
}
