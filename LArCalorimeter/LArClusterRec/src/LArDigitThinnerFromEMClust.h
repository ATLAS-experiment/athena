/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/** 
 * @class LArDigitsThinner
 * @brief Algorithm to copy a selected subset of LArDigits
 * 
 */


#ifndef LARCLUSTERREC_LArDigitThinnerFromEMClust_H
#define LARCLUSTERREC_LArDigitThinnerFromEMClust_H


#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteHandleKey.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "AthenaBaseComps/AthReentrantAlgorithm.h"

#include "LArIdentifier/LArOnlineID.h"

#include <bitset>

#include <vector>
#include <string>

#include "xAODCaloEvent/CaloClusterContainer.h"
#include "AthContainers/ConstDataVector.h"
#include "LArRawEvent/LArDigitContainer.h"
#include "LArCabling/LArOnOffIdMapping.h"

class LArDigitThinnerFromEMClust : public AthReentrantAlgorithm
{
 public:
  
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  ~LArDigitThinnerFromEMClust();
  
  StatusCode initialize() override;
  StatusCode execute(const EventContext& ctx) const override;
  StatusCode finalize() override;
 
  private:
    
    const LArOnlineID* m_onlineID{nullptr};

    SG::ReadHandleKey<LArDigitContainer> m_inputContainerKey{this, "InputContainerName", "FREE"};
    SG::WriteHandleKey<ConstDataVector<LArDigitContainer> > m_outputContainerKey{this, "OutputContainerName", "LArDigitContainer_EMClust"};
    SG::ReadHandleKey<xAOD::CaloClusterContainer> m_clusterContainerKey{this, "ClusterContainer", ""};

    SG::ReadCondHandleKey<LArOnOffIdMapping> m_larCablingKey{this, "LArOnOffMap", "LArOnOffIdMap"};

    //size_t m_nchannels;

    //unsigned int m_nevent;
    //unsigned int m_ncells;

};

#endif
