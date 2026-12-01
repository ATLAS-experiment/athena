//Dear emacs, this is -*- c++ -*-

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


/*
 * LArRTMParamExtractor
 *
 * This algorithm reads LArCaliWaveContainers and extract from each of the
 * LArCaliWaves the LArCaliPulseParams and LArDetCellParams parameters 
 * according to the corresponding RTM algorithms.
 *
 * Author:      Marco.Delmastro@cen.ch
 * 
 */

#ifndef LArRTMPARAMEXTRACTOR_H
#define LArRTMPARAMEXTRACTOR_H

#include <string>
#include <vector>
#include <atomic> 

#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "LArCabling/LArOnOffIdMapping.h"
#include "tbb/blocked_range.h"
#include "tbb/global_control.h"
#include "LArRawConditions/LArWFParams.h"
#include "LArWFParamTool.h" 
#include "LArRawConditions/LArCaliWave.h"
#include <memory>

#include "CxxUtils/checker_macros.h"


class LArWFParamTool;

class ATLAS_NOT_THREAD_SAFE LArRTMParamExtractor : public AthAlgorithm {
  //Acutally this algo can do internal multi-threading at finalize 
  //but not the way regular athenaMT works, so the thread-safety checker complains 

 public:

  using AthAlgorithm::AthAlgorithm;
  
  ~LArRTMParamExtractor();

  StatusCode initialize();
  StatusCode execute(const EventContext&)    {return StatusCode::SUCCESS;}
  StatusCode stop();
  StatusCode finalize(){return StatusCode::SUCCESS;}
  
 private:

  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKey{this,"CablingKey","LArOnOffIdMap","SG Key of LArOnOffIdMapping object"};
  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKeySC{this,"ScCablingKey","LArOnOffIdMapSC","SG Key of SC LArOnOffIdMapping object"};

  ToolHandle<LArWFParamTool> m_larWFParamTool{this,"LArWFParamTool","LArWFParamTool"};

  StringArrayProperty m_keylist{this, "KeyList", {}};
  BooleanProperty m_isSC{this, "isSC", false};
  BooleanProperty m_testmode{this, "TestMode", false};
  BooleanProperty m_dumpOmegaScan{this, "DumpOmegaScan", false};
  BooleanProperty m_dumpResOscill{this, "DumpResOscill", false};
  StringProperty m_omegaScanKey{this, "OmegaScanKey", "OmegaScan"};
  StringProperty m_resOscillKeyBefore{this, "ResOscillKeyBefore", "ResOscillBefore"};
  StringProperty m_resOscillKeyAfter{this, "ResOscillKeyAfter", "ResOscillAfter"};
  
  BooleanProperty m_ignoreDACselection{this, "IgnoreDACSelection", true};
  IntegerArrayProperty m_DAC{this, "DAC", {-1, -1, -1}};
  
  BooleanProperty m_extractTcal{this, "ExtractTcal", true};
  BooleanProperty m_extractFstep{this, "ExtractFstep", true};
  BooleanProperty m_extractOmega0{this, "ExtractOmega0", true};
  BooleanProperty m_extractTaur{this, "ExtractTaur", true};
  FloatProperty m_defaultTcal{this, "DefaultTcal", LArWFParamTool::DefaultNotSet};
  FloatProperty m_defaultFstep{this, "DefaultFstep", LArWFParamTool::DefaultNotSet};
  FloatProperty m_defaultOmega0{this, "DefaultOmega0", LArWFParamTool::DefaultNotSet};
  FloatProperty m_defaultTaur{this, "DefaultTaur", LArWFParamTool::DefaultNotSet};
  
  BooleanProperty m_recoverEmptyDB{this, "RecoverEmptyDB", false};
  
  StringProperty m_suffixRetrievedCaliPulse{this, "SuffixRetrievedCaliPulse", ""};
  StringProperty m_suffixRetrievedDetCell{this, "SuffixRetrievedDetCell", ""};
  std::string m_keyRetrievedCaliPulse;
  std::string m_keyRetrievedDetCell;
  
  StringProperty m_suffixExtractedCaliPulse{this, "SuffixExtractedCaliPulse", "_RTM"};
  StringProperty m_suffixExtractedDetCell{this, "SuffixExtractedDetCell", "_RTM"};
  std::string m_keyExtractedCaliPulse;
  std::string m_keyExtractedDetCell;
  
  // Grouping type
  StringProperty m_groupingType{this, "GroupingType", "FeedThrough"};

  // FT selection
  IntegerArrayProperty m_FT{this, "FT", {}};
  IntegerProperty m_PosNeg{this, "PosNeg", 0};
  // Slot selection
  IntegerArrayProperty m_Slot{this, "Slot", {}};
  // Calib line selection
  BooleanProperty m_Calibselection{this, "calibLineSelection", false};
  IntegerProperty m_Cline{this, "cLineGroup", 0};


   //Elements for TBB

  IntegerProperty m_nThreads{this, "nThreads", -1, "-1: No TBB, 0: Let TBB decide, >0 number of threads"};
  mutable std::atomic<unsigned> m_counter{0};

  class helperParams {
  public:
    helperParams(const LArCaliWave* cw, const HWIdentifier id, const unsigned g) : 
      caliWave(cw), chid(id),gain(g) {};

    const LArCaliWave* caliWave;                  //Input object
    std::optional<LArCaliWave> omegaScan;       //optional output object
    std::optional<LArCaliWave> resOscill0;	  //optional output object		
    std::optional<LArCaliWave> resOscill1;      //optional output object
    LArWFParams wfParams;                         //Outut object
    HWIdentifier chid;
    unsigned gain;
    bool success=true;
  };

  class ATLAS_NOT_THREAD_SAFE Looper {
    //The way this class gets used is actually thread-safe
  public:
    //Looper() = delete;
    Looper(std::vector<helperParams>* p, const LArOnOffIdMapping* cabling, const LArWFParamTool* t, 
	   MsgStream& ms,std::atomic<unsigned>& cnt ) : 
      m_tbbparams(p), m_cabling(cabling), m_tool(t), 
      m_msg(ms), m_counter(cnt) {};

    void operator() (const tbb::blocked_range<size_t>& r) const;

  private:
    std::vector<helperParams>* m_tbbparams;
    const LArOnOffIdMapping* m_cabling;
    const LArWFParamTool* m_tool;
    MsgStream& m_msg;
    std::atomic<unsigned>& m_counter;
  };



};

#endif
