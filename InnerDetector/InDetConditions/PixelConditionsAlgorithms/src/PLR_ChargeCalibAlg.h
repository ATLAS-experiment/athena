/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
/**
 * @file PixelConditionsAlgorithms/PLR_ChargeCalibAlg.h
 * @author Shaun Roe (based on code by Soshi Tsuno)
 * @date December 2026
 *
 */

#ifndef PIXELCONDITIONSALGORITHMS_PLR_CHARGECALIBALG_H
#define PIXELCONDITIONSALGORITHMS_PLR_CHARGECALIBALG_H

#include "AthenaBaseComps/AthCondAlgorithm.h"

#include "StoreGate/ReadCondHandleKey.h"
#include "AthenaPoolUtilities/CondAttrListCollection.h"
#include "InDetReadoutGeometry/SiDetectorElementCollection.h"

#include "StoreGate/WriteCondHandleKey.h"
#include "PixelConditionsData/PixelChargeCalibCondData.h"

class PLR_ID;

class PLR_ChargeCalibAlg : public AthCondAlgorithm {
  public:
    PLR_ChargeCalibAlg(const std::string& name, ISvcLocator* pSvcLocator);

    virtual StatusCode initialize() override final;
    virtual StatusCode execute(const EventContext& ctx) const override final;

  private:
    const PLR_ID* m_plrId{nullptr};

    SG::ReadCondHandleKey<InDetDD::SiDetectorElementCollection> m_plrDetEleCollKey
    {this, "PixelDetEleCollKey", "PLR_DetectorElementCollection", "Key of SiDetectorElementCollection for PLR"};

    SG::WriteCondHandleKey<PixelChargeCalibCondData> m_writeKey
    {this, "WriteKey", "PLR_ChargeCalibCondData", "Output charge calibration data"};
    
};

#endif
