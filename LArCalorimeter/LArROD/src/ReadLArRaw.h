/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/** 
 * @class ReadLArRaw
 * @brief CTB: code to read raw channels
 * 
 */

#ifndef ReadLArRaw_H
#define ReadLArRaw_H

#include "AthenaBaseComps/AthAlgorithm.h"
#include "LArCabling/LArOnOffIdMapping.h"
#include "StoreGate/ReadCondHandleKey.h"

#include <fstream>

/////////////////////////////////////////////////////////////////////////////

class LArOnlineID;
class LArEM_ID;

class ReadLArRaw:public AthAlgorithm {

 public:
  using AthAlgorithm::AthAlgorithm;
  virtual StatusCode initialize();
  virtual StatusCode execute(const EventContext& ctx);
  virtual StatusCode finalize();

 private:

  StringProperty m_ChannelContainerName{this, "LArRawChannelContainerName", "LArRawChannelContainer"};
  StringProperty m_dumpFile{this, "DumpFile", ""};
  std::ofstream m_outFile;

  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKey{this,"CablingKey","LArOnOffIdMap","SG Key of LArOnOffIdMapping object"};
  
  const LArOnlineID * m_onlineID{nullptr};
  const LArEM_ID*     m_larem_id{nullptr};


};

#endif
