/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/**
 * AlgoTool to correct for the oscillating noise in the HEC at the 
 * Combined EMEC-HEC-FCAl test beam 2004
 *
 * @author T. Barillari
 * @version  \$Id: LArDigitOscillationCorrTool.h,v 1.3 2007-10-04 16:37:59 mdelmast Exp $
 */
#ifndef LARCALIBUTILS_LARDIGITOSCILLATIONCORRTOOL_H
#define LARCALIBUTILS_LARDIGITOSCILLATIONCORRTOOL_H

#include "AthenaBaseComps/AthAlgTool.h"
#include "GaudiKernel/IIncidentListener.h"
#include "GaudiKernel/ToolHandle.h"

#include "LArElecCalib/ILArDigitOscillationCorrTool.h"
#include "LArElecCalib/ILArH6Oscillation.h"
#include "LArElecCalib/ILArRamp.h"

#include "LArCabling/LArOnOffIdMapping.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "LArIdentifier/LArOnlineID.h"
#include "CLHEP/Units/SystemOfUnits.h"

class LArDigitContainer;
class LArDigit;

class LArDigitOscillationCorrTool: public extends<AthAlgTool,ILArDigitOscillationCorrTool,IIncidentListener>
{
public:
  // constructor
  using base_class::base_class;

  // destructor 
  ~LArDigitOscillationCorrTool() = default;
 
  // initialize and finalize methods
  virtual StatusCode initialize() override;
  virtual void handle(const Incident&) override;
 
  StatusCode calculateEventPhase(const LArDigitContainer &theDC) override;
  StatusCode correctLArDigits(LArDigitContainer &theDC) override;
 
private:
 
  StatusCode retrieveDB();

  IntegerProperty m_priority{this, "BeginRunPriority", 1400};
  DoubleProperty m_nSigma{this, "SignalCutInSigma", 3.0};
  double m_eventPhase{0};
  DoubleProperty m_omega{this, "Omega", 1.024e6*CLHEP::hertz};

  const LArEM_ID*    m_emId{};
  const LArFCAL_ID*  m_fcalId{};
  const LArHEC_ID*   m_hecId{};
  const LArOnlineID* m_lar_on_id{};
 
  SG::ReadCondHandleKey<LArOnOffIdMapping> m_cablingKey{this, "OnOffMap", "LArOnOffIdMap", "SG key for mapping object"};
};

#endif




