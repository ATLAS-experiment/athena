/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

//Dear emacs, this is -*-c++-*-
#ifndef LARCALIBSHORTCORRECTOR_H
#define LARCALIBSHORTCORRECTOR_H

#include "AthenaBaseComps/AthAlgorithm.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "LArRecConditions/LArBadChannelCont.h"
#include "LArCabling/LArOnOffIdMapping.h"

#include "LArElecCalib/ILArPedestal.h"
#include "CxxUtils/checker_macros.h"

#include <vector>

class LArAccumulatedCalibDigit;
class CaloCell_ID;
class LArOnlineID;
class HWIdentifier;


class ATLAS_NOT_THREAD_SAFE LArCalibShortCorrector : public AthAlgorithm
{
 public:
  using AthAlgorithm::AthAlgorithm;
  ~LArCalibShortCorrector();

  //standard algorithm methods
  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) override;


 private:

  StatusCode findShortedNeighbors();

  SG::ReadCondHandleKey<LArBadChannelCont> m_BCKey {this, "BadChanKey", "LArBadChannel", "SG key for LArBadChan object"};
  SG::ReadCondHandleKey<LArOnOffIdMapping>  m_cablingKey{this, "OnOffMap", "LArOnOffIdMap", "SG key for mapping object"};
    
  const LArOnlineID*  m_onlineId{nullptr};
  const CaloCell_ID*  m_caloCellId{nullptr};
  
  //Algorithm-Properties:
  StringArrayProperty m_keylist{this, "KeyList", {}, "List of input keys (normally the 'HIGH','MEDIUM','LOW')"};
  StringProperty m_pedKey{this, "PedestalKey", "Pedestal", "Key of the pedestal object (to be subtracted)"};

  //private members
  std::vector<std::pair<HWIdentifier,HWIdentifier> > m_shortedNeighbors;
  typedef std::vector<std::pair<HWIdentifier,HWIdentifier> >::const_iterator SHORT_IT;
 
  bool m_shortsCached{false};
};

#endif
