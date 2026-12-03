/** emacs: this is -*- c++ -*- **/
/**
 **   @file    SiRegSelCondAlg.h        
 **                   
 **   @author  sutt
 **   @date    Tue  4 Feb 2020 15:25:00 CET
 **
 **   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 **/
 
#ifndef SiRegSelCondAlg_h
#define SiRegSelCondAlg_h

#include "GaudiKernel/ISvcLocator.h"

#include "AthenaBaseComps/AthCondAlgorithm.h"

#include "PixelConditionsData/PixelCablingCondData.h"
#include "SCT_Cabling/SCT_CablingData.h"
#include "InDetReadoutGeometry/SiDetectorElementCollection.h"
#include "StoreGate/ReadCondHandleKey.h"

#include "StoreGate/WriteCondHandleKey.h"

#include "IRegionSelector/IRegSelLUTCondData.h"

#include <string>


/////////////////////////////////////////////////////////////////////////////

class SiRegSelCondAlg : public AthCondAlgorithm {

public:

  using AthCondAlgorithm::AthCondAlgorithm;

  virtual StatusCode  initialize() override;
  virtual StatusCode  execute (const EventContext& ctx) const override;

 private:

  StringProperty  m_managerName{this, "ManagerName", ""};
  BooleanProperty m_printTable{this, "PrintTable", false};
  bool        m_useCabling{true};

  /// Sadly the PIxel and SCT cabling are different classes so need both, 
  /// even if only one is to be used
 
  SG::ReadCondHandleKey<SCT_CablingData> m_sctCablingKey
    {this, "SCT_CablingData", "", "SCT cabling key"};

  SG::ReadCondHandleKey<PixelCablingCondData> m_pixCablingKey
    {this, "PixelCablingCondData", "", "Pixel cabling key"};

  SG::ReadCondHandleKey<InDetDD::SiDetectorElementCollection> m_detEleCollKey
    {this, "DetEleCollKey", "PixelDetectorElementCollection", "Key of SiDetectorElementCollection for Pixel/SCT"};

  /// Output conditions object
  SG::WriteCondHandleKey<IRegSelLUTCondData> m_tableKey  
    { this, "RegSelLUT", "RegSelLUTCondData", "Region Selector lookup table" };

};

#endif // SiRegSelCondAlg_h
