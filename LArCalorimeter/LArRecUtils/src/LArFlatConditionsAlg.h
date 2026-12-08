//Dear emacs, this is -*- C++ -*- 

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARFLATCONDITIONSALG_H
#define LARFLATCONDITIONSALG_H

#include <Gaudi/Property.h>
#include "AthenaBaseComps/AthCondAlgorithm.h"
#include "LArIdentifier/LArOnlineID_Base.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "StoreGate/WriteCondHandleKey.h"

#include "AthenaPoolUtilities/CondAttrListCollection.h"

template<class T>
class LArFlatConditionsAlg: public AthCondAlgorithm {
 public:
  using AthCondAlgorithm::AthCondAlgorithm;
  ~LArFlatConditionsAlg() = default;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

 private:
  SG::ReadCondHandleKey<CondAttrListCollection> m_readKey{this,"ReadKey","","Key of the input CDO (AttrListCollection)"};
  SG::WriteCondHandleKey<T>  m_writeKey{this,"WriteKey","","Key of the output LArXYZFlat CDO"};

  Gaudi::Property<bool> m_isSC{this,"isSC",false};
  Gaudi::Property<bool> m_skipCheck{this,"skipCheck",false};
  const LArOnlineID_Base* m_onlineId=nullptr;
};

#include "LArFlatConditionsAlg.icc"




#include "LArCOOLConditions/LArPedestalFlat.h"
typedef LArFlatConditionsAlg<LArPedestalFlat> LArCondAlgPedestalFlat;

#include "LArCOOLConditions/LArAutoCorrSC.h"
typedef LArFlatConditionsAlg<LArAutoCorrSC> LArCondAlgAutoCorrSC;

#include "LArCOOLConditions/LArDAC2uAFlat.h"
typedef LArFlatConditionsAlg<LArDAC2uAFlat> LArCondAlgDAC2uAFlat;

#include "LArCOOLConditions/LArHVScaleCorrFlat.h"
typedef LArFlatConditionsAlg<LArHVScaleCorrFlat> LArCondAlgHVScaleCorrFlat;

#include "LArCOOLConditions/LArMinBiasSC.h"
typedef LArFlatConditionsAlg<LArMinBiasSC> LArCondAlgMinBiasSC;

#include "LArCOOLConditions/LArMinBiasAverageSC.h"
typedef LArFlatConditionsAlg<LArMinBiasAverageSC> LArCondAlgMinBiasAverageSC;

#include "LArCOOLConditions/LArMphysOverMcalFlat.h"
typedef LArFlatConditionsAlg<LArMphysOverMcalFlat> LArCondAlgMphysOverMcalFlat;

#include "LArCOOLConditions/LArOFCFlat.h"
typedef LArFlatConditionsAlg<LArOFCFlat> LArCondAlgOFCFlat;

#include "LArCOOLConditions/LArRampFlat.h"
typedef LArFlatConditionsAlg<LArRampFlat> LArCondAlgRampFlat;

#include "LArCOOLConditions/LArShapeFlat.h"
typedef LArFlatConditionsAlg<LArShapeFlat> LArCondAlgShapeFlat;

#include "LArCOOLConditions/LArfSamplSC.h"
typedef LArFlatConditionsAlg<LArfSamplSC> LArCondAlgfSamplSC;

#include "LArCOOLConditions/LAruA2MeVFlat.h"
typedef LArFlatConditionsAlg<LAruA2MeVFlat> LArCondAlguA2MeVFlat;

#include "LArCOOLConditions/LArOFCweightSC.h"
typedef LArFlatConditionsAlg<LArOFCweightSC> LArCondAlgOFCweightSC;

#include "LArCOOLConditions/LArNoiseFlat.h"
typedef LArFlatConditionsAlg<LArNoiseFlat> LArCondAlgNoiseFlat;


#endif
