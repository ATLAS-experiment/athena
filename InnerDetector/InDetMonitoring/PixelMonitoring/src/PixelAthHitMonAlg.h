/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
 */

#ifndef PIXELATHHITMONTOOL_H
#define PIXELATHHITMONTOOL_H

#include "PixelAthMonitoringBase.h"
#include "InDetConditionsSummaryService/IInDetConditionsTool.h"
#include "InDetRawData/PixelRDO_Container.h"
#include "PixelReadoutGeometry/IPixelReadoutManager.h"

class PixelID;

class PixelAthHitMonAlg: public PixelAthMonitoringBase {
public:
  PixelAthHitMonAlg(const std::string& name, ISvcLocator* pSvcLocator);
  virtual ~PixelAthHitMonAlg() = default;
  virtual StatusCode initialize() override;
  virtual StatusCode fillHistograms(const EventContext& ctx) const override;
  std::string findComponentString(int bec, int ld) const;
private:

  SG::ReadHandleKey<PixelRDO_Container> m_pixelRDOName {
    this, "RDOName", "PixelRDOs", "rdo data key"
  };

  BooleanProperty m_doOnline{this, "doOnline", false};
  BooleanProperty m_doLumiBlock{this, "doLumiBlock", false};
  BooleanProperty m_doLowOccupancy{this, "doLowOccupancy", false};
  BooleanProperty m_doHighOccupancy{this, "doHighOccupancy", false};
  BooleanProperty m_doHeavyIonMon{this, "doHeavyIonMon", false};
  BooleanProperty m_doFEPlots{this, "doFEPlots", false};
};
#endif
