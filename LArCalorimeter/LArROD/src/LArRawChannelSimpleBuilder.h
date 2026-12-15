/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/** 
 * @class LArRawChannelSimpleBuilder
 * @author Walter Lampl
 * @author Rob McPherson
 * @author Sandrine Laplace
 * @brief CTB simplified LArRawChannelBuilder using hardcoded calib. constants
 * 
 */

#ifndef LARRAWCHANNELSIMPLEBUILDER
#define LARRAWCHANNELSIMPLEBUILDER

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "LArRawEvent/LArRawChannelContainer.h"
#include "LArRawEvent/LArDigitContainer.h"
#include "CaloIdentifier/LArEM_ID.h"
#include "CaloIdentifier/LArFCAL_ID.h"
#include "CaloIdentifier/LArHEC_ID.h"
#include "LArRawConditions/LArADC2MeV.h"
#include "LArRecUtils/LArParabolaPeakRecoTool.h"
#include "LArCabling/LArOnOffIdMapping.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteHandleKey.h"
#include "CLHEP/Units/SystemOfUnits.h"

class LArRawChannelContainer;
class LArOnlineID;


class LArRawChannelSimpleBuilder : public AthReentrantAlgorithm
{

public:

  using AthReentrantAlgorithm::AthReentrantAlgorithm;
  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;
  virtual StatusCode finalize() override;


private:
  //Services & Tools 
  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKey{this, "OnOffMap", "LArOnOffIdMap", "SG key for mapping object"};
  SG::ReadCondHandleKey<LArADC2MeV> m_adc2mevKey
    { this, "ADC2MeVKey", "LArADC2MeV", "SG Key of the LArADC2MeV CDO" };
  const LArEM_ID*   m_emId{nullptr};
  const LArFCAL_ID* m_fcalId{nullptr};
  const LArHEC_ID*  m_hecId{nullptr};
  const LArOnlineID* m_onlineHelper{nullptr};

  ToolHandle<LArParabolaPeakRecoTool> m_peakParabolaTool{"LArParabolaPeakTool"};
  
  //Algo-properties
  SG::ReadHandleKey<LArDigitContainer> m_DataLocation
    { this, "DataLocation", "FREE", "" };
  SG::WriteHandleKey<LArRawChannelContainer> m_ChannelContainerName
    { this, "LArRawChannelContainerName", "LArRawChannels", "" };
  IntegerProperty m_imaxSamp{this, "maxSamp", 8};
  StringProperty m_mode{this, "RecoMode", "CUBIC"};
  StringProperty m_FCALmodeTime{this, "CubicRecoTimeModeFCAL", "LINEAR"};
  FloatProperty m_cubicAdcCut{this, "CubicAdcCut", 15.0};
  BooleanProperty m_useRampDB{this, "UseRampDB", false};
  BooleanProperty m_usePedestalDB{this, "UsePedestalDB", false};
  IntegerProperty m_averageSamplesEM{this, "AverageSamplesEM", 5};
  IntegerProperty m_averageSamplesHEC{this, "AverageSamplesHEC", 5};
  IntegerProperty m_averageSamplesFCAL{this, "AverageSamplesFCAL", 3};
  FloatProperty m_averageScaleEM{this, "AverageScaleEM", 2.6};
  FloatProperty m_averageScaleHEC{this, "AverageScaleHEC", 2.6};
  FloatProperty m_averageScaleFCAL{this, "AverageScaleFCAL", 1.8};
  
  float m_ADCtoMeVFCAL[3]{
    87.0 * CLHEP::MeV,  // FCAL1 High gain
    117.0 * CLHEP::MeV, // FCAL2 High gain
    193.0 * CLHEP::MeV  // FCAL3 High gain
  };
  float m_ADCtoMeVHEC[2]{
    static_cast<float>(136.0 / 9.8 * CLHEP::MeV), // HEC 1 Medium gain from Monika.  Need / 9.8  ??
    static_cast<float>(136.0 / 9.8 * CLHEP::MeV)  // HEC 2 Medium gain from Monika.  Need / 9.8  ??
  };
  float m_ADCtoMeVEMECInner[2]{
    20.0 * CLHEP::MeV, // EMEC IW s=1  High gain : fixed 18/8/2004 RMcP
    20.0 * CLHEP::MeV  // EMEC IW s=2 High gain : fixed 18/8/2004 RMcP
  };
  float m_ADCtoMeVEMECOuter[4]{
    16.0 * CLHEP::MeV, // EMEC OW pre, s=0
    16.0 * CLHEP::MeV, // EMEC OW s=1 High gain from Monika, approximate
    16.0 * CLHEP::MeV, // EMEC OW s=2 High gain from Monika, approximate
    16.0 * CLHEP::MeV  // EMEC OW s=3 High gain from Monika, approximate
  };
  float m_ADCtoMeVEMB[4]{
    7.0  * CLHEP::MeV, // EMB pre, s=0 High gain from Isabelle, approximate
    2.5  * CLHEP::MeV, // EMB s=1 High gain from Isabelle, approximate
    18.0 * CLHEP::MeV, // EMB s=2 High gain from Isabelle, approximate
    9.0  * CLHEP::MeV  // EMB s=3 High gain from Isabelle, approximate
  };
  
  UnsignedIntegerProperty m_iPedestal{this, "PedestalSample", 0};
};

#endif
