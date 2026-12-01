/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// ----------------------------------------------------------------------------
// Selecting a LArCaliWave according DAC
//
// Author: P. Strizenec
// September 2008
// ----------------------------------------------------------------------------

#ifndef LARCALIWAVESELECTOR_H
#define LARCALIWAVESELECTOR_H

#include "AthenaBaseComps/AthAlgorithm.h"
#include "LArCabling/LArOnOffIdMapping.h"
#include "StoreGate/ReadCondHandleKey.h"

#include <vector>
#include <string>
#include <map>

typedef std::pair< std::pair<int,int>, int> DetGain;

class LArOnlineID;
class CaloCell_ID;

class LArCaliWaveSelector : public AthAlgorithm
{
 public:
  using AthAlgorithm::AthAlgorithm;
  ~LArCaliWaveSelector();

  StatusCode initialize();
  StatusCode execute(const EventContext&) { return StatusCode::SUCCESS;};
  StatusCode stop();
  StatusCode finalize(){ return StatusCode::SUCCESS;}
    
 private:

  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKey{this,"CablingKey","LArOnOffIdMap","SG Key of LArOnOffIdMapping object"};

  void parseSelection();

  const CaloCell_ID *m_cellID{nullptr};

  std::map<DetGain, int> m_mapDAC;
  unsigned short m_gmask{0};

  StringArrayProperty m_keyList{this, "KeyList", {}};
  StringArrayProperty m_selectionList{this, "SelectionList", {}};
  StringProperty m_outputKey{this, "KeyOutput", ""};
  StringProperty m_groupingType{this, "GroupingType", "ExtendedFeedThrough"};

};  

#endif
