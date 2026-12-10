/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef LARCONDITIONSTEST_LAROFCTOOFC_H
#define LARCONDITIONSTEST_LAROFCTOOFC_H 1

// STL includes
#include <string>

#include "AthenaBaseComps/AthAlgorithm.h"


class LArOFCtoOFC
  : public ::AthAlgorithm
{ 

  /////////////////////////////////////////////////////////////////// 
  // Public methods: 
  /////////////////////////////////////////////////////////////////// 
 public: 

  /// Constructor with parameters: 
  using AthAlgorithm::AthAlgorithm;

  /// Destructor: 
  virtual ~LArOFCtoOFC(){}; 

  virtual StatusCode  initialize() override {return StatusCode::SUCCESS;};
  virtual StatusCode  execute(const EventContext&) override {return StatusCode::SUCCESS;};
  virtual StatusCode  stop() override;

 private: 

  Gaudi::Property<std::string> m_inKey{this, "inKey", "LArOFC_4_3_picked"};
  Gaudi::Property<std::string> m_inShapeKey{this, "inShapeKey", "LArShape_4_3_picked"};
  Gaudi::Property<std::string> m_outKey{this, "outKey", "LArOFC"};
  Gaudi::Property<std::string> m_outShapeKey{this, "outShapeKey", "LArShape"};
  Gaudi::Property<bool> m_HECshift{this, "ShiftHEC", true}; // add 0 in front for HEC ?
  Gaudi::Property<bool> m_doShape{this, "doShape", false}; // fill also the shape ?
  Gaudi::Property<unsigned> m_numAdd{this, "NullsAdded", 1}; // How many 0 to add

}; 

#endif //> !LARCONDITIONSTEST_LArOFCtoOFC_H
