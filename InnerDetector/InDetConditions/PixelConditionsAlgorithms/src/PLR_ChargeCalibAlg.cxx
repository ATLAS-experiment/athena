/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "PLR_ChargeCalibAlg.h"
#include "InDetIdentifier/PLR_ID.h"
#include "Identifier/IdentifierHash.h"
#include "InDetReadoutGeometry/SiDetectorElement.h"
#include "PixelReadoutGeometry/PixelModuleDesign.h"
#include "PixelReadoutDefinitions/PixelReadoutDefinitions.h" //Diode types
#include "PixelConditionsData/ChargeCalibParameters.h" //LegacyFitParameters, LinearFitParameters, Thresholds, Resolutions
#include "PixelConditionsData/ChargeCalibrationBundle.h"
#include "PixelConditionsData/PixelChargeCalibUtils.h"

#include "GaudiKernel/EventIDRange.h"
//
#include <memory>


using  PixelChargeCalib::numChipsAndTechnology;

using namespace PixelChargeCalib; //containing LegacyFitParameters etc
using InDetDD::enum2uint;

namespace{
 
  const Thresholds thresholds{-1, 70, 190, 1200}; //value, sigma, noise, inTimeThresh
  const LegacyFitParameters fit{70.2f, -3561.25f, 26000.0f, LegacyFitParameters::defaultOverflow};
  constexpr unsigned int halfModuleThreshold{8};
    
  EventIDRange
  infiniteEventRange(){
    const EventIDBase start{EventIDBase::UNDEFNUM, EventIDBase::UNDEFEVT, 0,                       0,                       EventIDBase::UNDEFNUM, EventIDBase::UNDEFNUM};
    const EventIDBase stop {EventIDBase::UNDEFNUM, EventIDBase::UNDEFEVT, EventIDBase::UNDEFNUM-1, EventIDBase::UNDEFNUM-1, EventIDBase::UNDEFNUM, EventIDBase::UNDEFNUM};
    return EventIDRange{start, stop};
  }
}


PLR_ChargeCalibAlg::PLR_ChargeCalibAlg(const std::string& name, ISvcLocator* pSvcLocator):
  ::AthCondAlgorithm(name, pSvcLocator){
   
}

StatusCode PLR_ChargeCalibAlg::initialize() {
  ATH_CHECK(detStore()->retrieve(m_plrId,"PLR_ID"));
  ATH_CHECK(m_plrDetEleCollKey.initialize());
  ATH_CHECK(m_writeKey.initialize());
  return StatusCode::SUCCESS;
}

StatusCode PLR_ChargeCalibAlg::execute(const EventContext& ctx) const {

  SG::WriteCondHandle<PixelChargeCalibCondData> writeHandle(m_writeKey, ctx);
  if (writeHandle.isValid()) {
    ATH_MSG_DEBUG("CondHandle " << writeHandle.fullKey() << " is already valid.. In theory this should not be called, but may happen if multiple concurrent events are being processed out of order.");
    return StatusCode::SUCCESS;
  }

  SG::ReadCondHandle<InDetDD::SiDetectorElementCollection> pixelDetEleHandle(m_plrDetEleCollKey, ctx);
  const InDetDD::SiDetectorElementCollection* elements(*pixelDetEleHandle);
  if (not pixelDetEleHandle.isValid() or elements==nullptr) {
    ATH_MSG_FATAL(m_plrDetEleCollKey.fullKey() << " is not available.");
    return StatusCode::FAILURE;
  }
  static constexpr std::array<InDetDD::PixelDiodeType, enum2uint(InDetDD::PixelDiodeType::N_DIODETYPES)> diodeTypes
    = {InDetDD::PixelDiodeType::NORMAL, InDetDD::PixelDiodeType::LONG, InDetDD::PixelDiodeType::GANGED, InDetDD::PixelDiodeType::LARGE};
  const auto hashMax = m_plrId->wafer_hash_max();
  // Construct the output Cond Object and fill it in
  auto pChargeCalibData = std::make_unique<PixelChargeCalibCondData>(hashMax);
  //
  
  for (unsigned int moduleHash{}; moduleHash != hashMax; ++moduleHash) {
      IdentifierHash wafer_hash = IdentifierHash(moduleHash);
      const InDetDD::SiDetectorElement *element = elements->getDetectorElement(wafer_hash);
      if (!element) {
        ATH_MSG_ERROR("Missing PLR detector element for wafer hash " << moduleHash);
        return StatusCode::FAILURE;
      }
      const auto & design = static_cast<const InDetDD::PixelModuleDesign&>(element->design());
      const unsigned int circuits = design.numberOfCircuits();
      unsigned int numFE = circuits < halfModuleThreshold ? circuits : 2 * circuits;
      const std::vector<Thresholds> perFEThresholds(numFE, thresholds);
      const std::vector<LegacyFitParameters> perFEFits(numFE, fit);
      const std::vector<LinearFitParameters> perFELinearFits(numFE);
      for (const auto type : diodeTypes) {
        pChargeCalibData->setThresholds(type, moduleHash, perFEThresholds);
        pChargeCalibData->setLegacyFitParameters(type, moduleHash, perFEFits);
        pChargeCalibData->setLinearFitParameters(type, moduleHash, perFELinearFits);
      }
      pChargeCalibData->setTotResolutions(moduleHash, std::vector<Resolutions>(numFE));
    }
    
  
  const auto & rangeW = infiniteEventRange();
  if (writeHandle.record(rangeW, std::move(pChargeCalibData)).isFailure()) {
    ATH_MSG_FATAL("Could not record PixelChargeCalibCondData " << writeHandle.key() << " with EventRange " << rangeW << " into Conditions Store");
    return StatusCode::FAILURE;
  }
  ATH_MSG_INFO("recorded new CDO " << writeHandle.key() << " with range " << rangeW << " into Conditions Store");

  return StatusCode::SUCCESS;
}

