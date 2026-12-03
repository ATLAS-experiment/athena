/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

///////////////////////////////////////////////////////////////////
// TRT_TrackTimingTool.h, (c) ATLAS Detector software
///////////////////////////////////////////////////////////////////

#ifndef TRTTRACKTIMINGTOOL_H
#define TRTTRACKTIMINGTOOL_H

#include <vector>

#include "GaudiKernel/ToolHandle.h"
#include "AthenaBaseComps/AthAlgTool.h"
#include "ITRT_TrackTimingTool.h"
#include "TrkTrack/Track.h"
#include "Particle/TrackParticle.h"
#include "TrkParticleBase/TrackParticleBase.h"
#include "TrkSpaceTimePoint/SpaceTimePointBase.h"
#include "TrkSpaceTimePoint/SpaceTimePoint.h"
#include "InDetRIO_OnTrack/TRT_DriftCircleOnTrack.h"

#include "StoreGate/ReadHandleKey.h"

#include "TrkFitterInterfaces/ITrackFitter.h"
#include "IInDetCosmicsEventPhaseTool.h"

#include "TRT_ConditionsServices/ITRT_CalDbTool.h"
#include "xAODEventInfo/EventInfo.h"

class AtlasDetectorID;
class Identifier;

namespace Trk{
  class ITrackFitter;
}

/** @class TRT_TrackTimingTool is a wrapper that passes on the track time, as measured in TRT, to MuonCombinedTimingTools
      
    @author  Sasa Fratina, Brett Jackson
*/  

namespace InDet
{

  class IInDetCosmicsEventPhaseTool;

class TRT_TrackTimingTool : virtual public ITRT_TrackTimingTool, public AthAlgTool {
  public:
    TRT_TrackTimingTool(const std::string&, const std::string&, const IInterface*);

    /** default destructor */
      
    /** standard Athena-Algorithm method */
    virtual StatusCode initialize();

      /** standard Athena-Algorithm method */
      virtual StatusCode finalize();

    virtual std::vector<Trk::SpaceTimePoint*> timeMeasurements(const Trk::Track& trk, const Trk::SegmentCollection *sgmColl = 0) const;
    virtual std::vector<Trk::SpaceTimePoint*> timeMeasurements(const Trk::TrackParticleBase& trk) const; // calls the above
    virtual std::vector<Trk::SpaceTimePoint*> timeMeasurements(std::vector<const Trk::Segment*> segments) const; // will return empty vector!
    
       /** calculate the time from drift radius - when RDO hits are not available - for running on AODs */
        float getTrackTimeFromDriftRadius(const Trk::Track* track, int &nHits) const;
  
  private:
      
    /** tools - this is the tool that actually does the work */
    PublicToolHandle<Trk::ITrackFitter>    m_ITrackFitter{this, "FitterTool", "Trk::GlobalChi2Fitter/InDetTrackFitter"}; // refit the ID track if measurements on track are not available
    PublicToolHandle<InDet::IInDetCosmicsEventPhaseTool> m_eventPhaseTool{this, "EventPhaseTool", ""}; //<! Cosmics Event Phase tool

    ToolHandle<ITRT_CalDbTool> m_caldbtool{this, "TRTCalDbTool", "TRT_CalDbTool"};//!< TRT Calibration DB tool

    BooleanProperty m_doEtaCorrection{this, "DoEtaCorrection", true};
    BooleanProperty m_debug{this, "DebugMissingMeasurement", false};
    SG::ReadHandleKey<xAOD::EventInfo> m_EventInfoKey{this, "EventInfoKey", "ByteStreamEventInfo"};  //!< Current event


	
	/** eta-dependent corrections, called if m_doEtaCorrection == true */ 
	float etaCorrection(const Trk::Track& track) const;

	/** get basic track info to know which function needs to be called, and calculate the position */
	void trackInformation(const Trk::Track& track, Amg::Vector3D &position, int &nTRTdriftCircles, int &nMissingRDOs, int &nMissingTrackParameters, int &nUsedHits) const;	
		
    /** private debugging function for commissioning phase */
    void debugMissingMeasurements(const Trk::Track& trk) const;

  }; 

}

#endif 
