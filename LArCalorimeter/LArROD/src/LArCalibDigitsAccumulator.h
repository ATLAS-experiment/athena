/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/**
 * @class LArCalibDigitsAccumulator
 * @version \$Id: LArCalibDigitsAccumulator.h,v 1.8 2008-06-12 14:51:35 lafaye Exp $
 * @author Sandrine Laplace <laplace@lapp.in2p3.fr>
 * @date 22-January-2006
 * @brief Emulator of DSP code in accumulation calibration mode
 *
 * Input to this algorithm are LArCalibDigits. These LArCalibDigits are accumulated
 * (sum and squared sum)over a number of triggers given by the calibration run settings. 
 * Intermediate sums are also computed if the JO property "StepOfTriggers" is set to 
 * a larger number than one. The output of the algorithm is a LArAccumulatedCalibDigitContainer.
 *   */


#ifndef LARCALIBDIGITSACCUMULATOR
#define LARCALIBDIGITSACCUMULATOR
#include <sstream>

#include "AthenaBaseComps/AthAlgorithm.h"
#include "CLHEP/Units/SystemOfUnits.h"
#include "GaudiKernel/ToolHandle.h"
#include "LArRawEvent/LArCalibDigitContainer.h"
#include "LArRawEvent/LArAccumulatedCalibDigitContainer.h"
#include "LArIdentifier/LArOnlineID_Base.h"
#include "StoreGate/StoreGateSvc.h"
#include "LArRawConditions/LArCalibParams.h"
#include "LArRecConditions/LArCalibLineMapping.h"
#include "LArCabling/LArOnOffIdMapping.h"
#include "CaloDetDescr/ICaloSuperCellIDTool.h"
class LArCalibDigitsAccumulator : public AthAlgorithm
{

public:
  using AthAlgorithm::AthAlgorithm;
  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);
  StatusCode finalize();

 /** 
   * @brief Class of intermediate accumulations.
   *
   * The first index of the vector of vector is the step of intermediate
   * accumulation (0 is for total accumulation, i>0 for intermediate 
   * accumulations), while the second index is for the sample.  */
  class LArAccumulated{
  public:
    unsigned int m_ntrigger;
    int m_nused;
    unsigned int m_onlineId;
    std::vector< uint64_t > m_sum;
    std::vector< uint64_t > m_sum2;
    LArAccumulated() : m_ntrigger(0), m_nused(0), m_onlineId(0) {};
  };

private:

  static std::string getPatternName(const std::string& gain, bool isPulsed, int delay, int dac);

  ToolHandle<ICaloSuperCellIDTool> m_sc2ccMappingTool{"CaloSuperCellIDTool"};

  SG::ReadCondHandleKey<LArCalibLineMapping> m_calibMapKey{this,"CalibCablingKey","LArCalibLineMap","SG Key of LArCalibLineMapping object"};


  SG::ReadCondHandleKey<LArCalibLineMapping> m_calibMapSCKey{this,"CalibMapSCKey","LArCalibIdMapSC","SG Key of calib line mapping object"};


  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKey{this, "OnOffMap", "LArOnOffIdMap", "SG key for mapping object"};
  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKeySC{this,"ScCablingKey","LArOnOffIdMapSC","SG Key of SC LArOnOffIdMapping object"};

  const LArOnlineID_Base* m_onlineHelper{nullptr};

 /** 
   * @brief Store delay.
   * */
  int m_delay{-1};

 /** 
   * @brief LArAccumulatedCalibDigitContainer name.
   * */
  StringProperty m_calibAccuDigitContainerName{this, "LArAccuCalibDigitContainerName", "", "LArAccumulatedCalibDigits"};  // do we need this?

 /** 
   * @brief list of key for input digit container (=gain)
   * */
  StringArrayProperty m_keylist{this, "KeyList", {}};

 /** 
   * @brief Number of intermediate accumulations (JO property)
   * */
  UnsignedIntegerProperty m_nStepTrigger{this, "StepOfTriggers", 1};

 /** 
   * @brief Set delay scale.
   * */
  DoubleProperty m_delayScale{this, "DelayScale", 1*CLHEP::ns};

 /** 
   * @brief Tells you whether you keep only pulsed cells or all cells
   * */
  BooleanProperty m_keepPulsed{this, "KeepOnlyPulsed", false};

 /** 
   * @brief Tells you whether you run on SuperCells or Cells
   * */
  BooleanProperty m_isSC{this, "isSC", false};

 /** 
   * @brief Tells you whether you keep only fully pulsed supercells or all supercells
   * */
  BooleanProperty m_keepFullyPulsedSC{this, "KeepFullyPulsedSC", false};

 /** 
   * @brief Percentage of the used triggers that we will skip over at the end, in order ot ensure that the accumulation is done, even if there are lots of missing events from SC
   * */
  DoubleProperty m_DropPercentTrig{this, "DropPercentTrig", 10};
  
  /** 
   * @brief Vector (index=hash ID) of accumulation quantities
   * */
  std::map<std::string, std::vector<LArAccumulated> > m_Accumulated_map;
  
  /** 
   * @brief Event counter
   * */
  unsigned int m_event_counter{0};
  unsigned int m_eventNb = 0U;

  /** 
   * @brief Samples to shift by, usually used in the case of SCs
   * */
  IntegerProperty m_sampleShift{this, "SampleShift", 0};
};

#endif
