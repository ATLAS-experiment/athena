/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARCONDITIONSTEST_LARPHYSWAVETOSHAPESC_H
#define LARCONDITIONSTEST_LARPHYSWAVETOSHAPESC_H 1

// STL includes
#include <string>

#include "AthenaBaseComps/AthAlgorithm.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "LArCabling/LArOnOffIdMapping.h"
#include "LArRawConditions/LArPhysWaveContainer.h"
#include "LArIdentifier/LArOnline_SuperCellID.h"

#include "GaudiKernel/ToolHandle.h"

class LArPhysWaveToShapeSC
  : public ::AthAlgorithm
{ 

  /////////////////////////////////////////////////////////////////// 
  // Public methods: 
  /////////////////////////////////////////////////////////////////// 
 public: 

  using AthAlgorithm::AthAlgorithm;

  /// Destructor: 
  virtual ~LArPhysWaveToShapeSC() = default; 

  // Athena algorithm's Hooks
  virtual StatusCode  initialize() override;
  virtual StatusCode  stop() override;

 private: 

  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKeySC{this,"SCCablingKey","LArOnOffIdMapSC","SG Key of SC LArOnOffIdMapping object"};
  SG::ReadCondHandleKey<LArPhysWaveContainer> m_waveKey{this,"PhysWaveKey","LArPhysWave","SG Key of SC Phys Wave object"};
  Gaudi::Property<unsigned> m_nsample{this,"NSamples",32,"Number of samples to create"};

  const LArOnline_SuperCellID* m_onlineSCID{};
  /// Default constructor: 
  LArPhysWaveToShapeSC();


}; 

#endif //> !LARCONDITIONSTEST_LARPHYSWAVETOSHAPESC_H
