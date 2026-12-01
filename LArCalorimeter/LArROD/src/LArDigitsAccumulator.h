/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/**
 * @class LArDigitsAccumulator
 * @author Sandrine Laplace <laplace@lapp.in2p3.fr>
 * @date 18-06-2008
 * @brief Emulator of DSP code in accumulation pedestal mode
 *
 *   */


#ifndef LARDIGITSACCUMULATOR
#define LARDIGITSACCUMULATOR

#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "LArRawEvent/LArDigitContainer.h"
#include "LArRawEvent/LArAccumulatedDigitContainer.h"
#include "LArIdentifier/LArOnlineID_Base.h"
#include "LArRecConditions/LArCalibLineMapping.h"
#include "StoreGate/StoreGateSvc.h"

class LArDigitsAccumulator : public AthAlgorithm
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
    std::vector<uint64_t>     m_samplesum;
    std::vector<uint64_t>     m_matrix;
    LArAccumulated() : m_ntrigger(0), m_nused(0), m_onlineId(0) {};
  };

private:

  const LArOnlineID_Base* m_onlineHelper{nullptr};

  typedef std::vector<LArAccumulatedDigit*> ACCUMDIGIT_VEC;
  ACCUMDIGIT_VEC m_my_vec;

 /** 
   * @brief LArAccumulatedDigitContainer name.
   * */
  StringProperty m_AccuDigitContainerName{this, "LArAccuDigitContainerName", "LArAccumulatedDigits"};

 /** 
   * @brief list of key for input digit container (=gain)
   * */
  StringArrayProperty m_keylist{this, "KeyList", {}};

 /** 
   * @brief Number of triggers per step
   * */
  UnsignedIntegerProperty m_NtriggersPerStep{this, "NTriggersPerStep", 100};

 /** 
   * @brief Number of steps
   * */
  UnsignedIntegerProperty m_nStepTrigger{this, "StepOfTriggers", 30};



 /** 
   * @brief Percentage of the used triggers that we will skip over at the end, in order ot ensure that the accumulation is done, even if there are lots of missing events from SC
   * */
  DoubleProperty m_DropPercentTrig{this, "DropPercentTrig", 10};


 /** 
   * @brief Vector (index=hash ID) of accumulation quantities
   * */
  std::vector<LArAccumulated> m_Accumulated;

 /** 
   * @brief Event counter
   * */
  unsigned int m_event_counter{0};

 /** 
   * @brief Tells you wether you run on SuperCells or Cells
   * */
  BooleanProperty m_isSC{this, "isSC", false};

};

#endif
