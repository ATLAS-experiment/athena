//Dear emacs, this is -*-c++-*-
/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARCELLREC_LARCELLNOISEMASKINGTOOL_H
#define LARCELLREC_LARCELLNOISEMASKINGTOOL_H

#include "AthenaBaseComps/AthAlgTool.h"
#include "CaloInterface/ICaloCellMakerTool.h"
#include "LArRecConditions/LArBadChannelMask.h"
#include "LArRecConditions/LArBadChannelCont.h"
#include "CaloIdentifier/CaloCell_ID.h"

class LArCellNoiseMaskingTool
  : public extends<AthAlgTool, ICaloCellMakerTool>
{
public:    
  using base_class::base_class;


  virtual StatusCode initialize() override;

  // update theCellContainer
  virtual StatusCode process (CaloCellContainer * theCellContainer,
                              const EventContext& ctx) const override;


 private:
  Gaudi::Property<std::vector<std::string> > m_problemsToMask{this,"ProblemsToMask",{},
      "Bad-Channel categories to mask entirly"}; 
  Gaudi::Property<std::vector<std::string> > m_sporadicProblemsToMask{this,"SporadicProblemsToMask",{},
      "Bad-Channel categories to mask in case of sporadic noise"}; 
  SG::ReadCondHandleKey<LArBadChannelCont> m_bcContKey {this, "BadChanKey", "LArBadChannel", 
      "SG key for LArBadChan object"};
  
  
  LArBadChannelMask m_noiseMask;
  LArBadChannelMask m_sporadicNoiseMask;
  
  Gaudi::Property<int> m_qualityCut{this, "qualityCut", 65536, "Quality cut for sporadic noise channel"};
  std::vector<int> m_caloNums{static_cast<int>(CaloCell_ID::LAREM),
                              static_cast<int>(CaloCell_ID::LARHEC),
                              static_cast<int>(CaloCell_ID::LARFCAL)};
  bool m_maskNoise{true};
  bool m_maskSporadic{true};
};

#endif

