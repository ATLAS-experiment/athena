/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

///////////////////////////////////////////////////////////////////
// InDetCosmicsEventPhaseTool.h, (c) ATLAS Detector software
///////////////////////////////////////////////////////////////////

#ifndef INDETINDETCOSMICSEVENTPHASETOOL_H
#define INDETINDETCOSMICSEVENTPHASETOOL_H

#include "GaudiKernel/AlgTool.h"
#include "AthenaBaseComps/AthAlgTool.h"
#include "GaudiKernel/ToolHandle.h"

#include "TRT_ConditionsServices/ITRT_CalDbTool.h"
#include "IInDetCosmicsEventPhaseTool.h"
#include "TRT_ConditionsData/AverageT0.h"
#include "StoreGate/ReadCondHandleKey.h"

class AtlasDetectorID;
class Identifier;
namespace Trk{
  class Track;
  class Segment;
}

namespace InDet 
{

  /** @class InDetCosmicsEventPhaseTool 
  @author  Brett Jackson <brett.david.jackson@cern.ch>
  
  This tool is essentially copy and pasted from the TRTCosmicsEventPhase algorithm.
  */  
  
  class InDetCosmicsEventPhaseTool : virtual public IInDetCosmicsEventPhaseTool, public AthAlgTool
    {
    public:
      InDetCosmicsEventPhaseTool(const std::string&,const std::string&,const IInterface*);
      
      /** default destructor */
      
      /** standard Athena-Algorithm method */
      virtual StatusCode initialize();
      /** standard Athena-Algorithm method */
      virtual StatusCode finalize  ();
      
      /** finds event phase of a track from the leading edge */
      double findPhase(const Trk::Track *track) const;
      
      /** finds event phase of a segment from the leading edge */
      double findPhase(const Trk::Segment *segment) const;
      
      /** finds event phase of a track from the trailing edge */
      double findPhaseFromTE(const Trk::Track *track) const;
      
    private:
      

      SG::ReadCondHandleKey<TRTCond::AverageT0> m_T0ReadKey{this,"T0ReadKey","AverageT0","Average T0 in-key"};      
      
      ToolHandle<ITRT_CalDbTool> m_caldbtool{this, "TRTCalDbTool", "TRT_CalDbTool"};//!< TRT Calibration DB tool
      
      DoubleProperty m_globalOffset{this, "GlobalOffset", 10.};
      BooleanProperty m_useNewEP{this, "UseNewEP", true};
    }; 
}

#endif 
