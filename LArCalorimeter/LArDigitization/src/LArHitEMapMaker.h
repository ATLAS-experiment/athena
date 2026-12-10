/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARDIGITIZATION_LARDIGITMAKER_H
#define LARDIGITIZATION_LARDIGITMAKER_H

#include "AthenaBaseComps/AthAlgorithm.h"

#include "PileUpTools/IPileUpTool.h"

#include "GaudiKernel/ToolHandle.h"

class LArHitEMapMaker : public AthAlgorithm
{
 public:

  using AthAlgorithm::AthAlgorithm;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) override;
  virtual bool isClonable() const override final { return true; }

 private:

  ToolHandle<IPileUpTool> m_LArPileUpTool{this, "LArPileUpTool", "LArPileUpTool", "Tool to perform the real work"};

};

#endif
