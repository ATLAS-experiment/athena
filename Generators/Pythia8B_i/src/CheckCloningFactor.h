/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#pragma once
#include "AthenaBaseComps/AthAlgorithm.h"
#include "GaudiKernel/ServiceHandle.h"

/// Dump MC event record
class CheckCloningFactor : public AthAlgorithm {
public:

  using AthAlgorithm::AthAlgorithm;
  StatusCode initialize();
  StatusCode execute(const EventContext& ctx);
  StatusCode finalize();

  Gaudi::Property<std::string> m_key{this, "McEventKey", "GEN_EVENT"};
  Gaudi::Property<double> m_tolerance{this, "Tolerance", 0.000001};
  int m_eventCount{0};
  std::vector<double> bqKinematics[3]; 
};

