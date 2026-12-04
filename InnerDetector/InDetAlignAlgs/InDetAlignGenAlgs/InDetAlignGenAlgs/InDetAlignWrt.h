/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef INDETALIGNGENALGS_INDETALIGNWRT_H
#define INDETALIGNGENALGS_INDETALIGNWRT_H

#include <vector>
#include <string>
#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "AthenaKernel/IOVTime.h"
#include "InDetAlignGenTools/IInDetAlignDBTool.h"

#include "xAODEventInfo/EventInfo.h"

class InDetAlignWrt:public AthAlgorithm
{
public:
  using AthAlgorithm::AthAlgorithm;

  StatusCode  initialize(void);    
  StatusCode  execute(const EventContext& ctx);
  StatusCode  finalize(void);  

private: 
  PublicToolHandle<IInDetAlignDBTool> m_iddbtool{this, "InDetAlignDBTool", "InDetAlignDBTool"};
  PublicToolHandle<IInDetAlignDBTool> m_migratetool{this, "InDetAlignMigrateTool", "InDetAlignDBTool/InDetAlignMigrate"};
  const xAOD::EventInfo* p_eventinfo{nullptr};
  bool m_setup{false};

  // algorithm parameters
  BooleanProperty m_par_create{this, "Create", true};
  BooleanProperty m_par_wrt{this, "Write", false};
  BooleanProperty m_par_wrtiov{this, "WriteIOV", true};
  BooleanProperty m_par_print{this, "PrintDB", false};
  BooleanProperty m_par_migrate{this, "Migrate", false};
  StringProperty m_par_rfile{this, "RFile", ""};
  StringProperty m_par_wfile{this, "WFile", ""};
  StringProperty m_par_dispfile{this, "DispFile", ""};
  BooleanProperty m_par_ntuple{this, "RWNtuple", false};
  IntegerProperty m_par_wrtrun{this, "WriteRun", -1};
  IntegerProperty m_par_wrtevent{this, "WriteEvent", 0};
  UnsignedIntegerProperty m_par_run1{this, "ValidRun1", IOVTime::MINRUN};  // IOV to be filled
  UnsignedIntegerProperty m_par_run2{this, "ValidRun2", IOVTime::MAXRUN};
  UnsignedIntegerProperty m_par_evt1{this, "ValidEvent1", IOVTime::MINEVENT};
  UnsignedIntegerProperty m_par_evt2{this, "ValidEvent2", IOVTime::MAXEVENT};
  StringProperty m_par_iovtag{this, "IOVTag", ""};
  StringProperty m_par_dbtoolinst{this, "DBToolInst", "InDetAlignDBTool"};

  // parameters to add displacements
  IntegerProperty m_par_dispmode{this, "DispMode", 0};
  IntegerProperty m_par_dettype{this, "DispDet", -1};
  IntegerProperty m_par_bec{this, "DispBec", -1};
  IntegerProperty m_par_layer{this, "DispLayer", -1};
  IntegerProperty m_par_ring{this, "DispRing", -1};
  IntegerProperty m_par_sector{this, "DispSector", -1};
  FloatProperty m_par_rphidisp{this, "DispRphi", 0.1};
  FloatProperty m_par_rdisp{this, "DispR", 0.2};
  FloatProperty m_par_zdisp{this, "DispZ", 0.3};
  IntegerProperty m_par_systdisp{this, "DispSyst", 1};
  IntegerProperty m_par_irskip{this, "RndmSkip", 0};
  IntegerProperty m_par_dispcsc{this, "DispCSC", 0};
  BooleanProperty m_par_writetop{this, "WriteTopTrans", false};
  StringProperty m_par_topname{this, "TopTransFile", ""};

  // private methods
  void DispDB();
  void dispFile();
  void doOutput();
  void genTopTrans();
  void doMigration();
};

#endif // INDETALIGNGENALGS_INDETALIGNWRT_H
