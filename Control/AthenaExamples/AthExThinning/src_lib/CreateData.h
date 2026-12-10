///////////////////////// -*- C++ -*- /////////////////////////////

/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// CreateData.h 
// Header file for class CreateData
// Author: S.Binet<binet@cern.ch>
/////////////////////////////////////////////////////////////////// 
#ifndef ATHEXTHINNING_CREATEDATA_H 
#define ATHEXTHINNING_CREATEDATA_H 

/** @class AthExThinning::CreateData A simple algorithm to create dummy 
 *  4-momentum-like data classes: @c AthExParticle as well as dummy decays
 *  (@c AthExDecay) made up from 2 @c AthExParticle and a more involved class 
 *  (@c AthExElephantino) holding 4 pointers to some elements of the 
 *  @c AthExParticles container.
 */

// STL includes
#include <string>
#include <vector>


// FrameWork includes
#include "AthenaBaseComps/AthAlgorithm.h"
#include "Gaudi/Property.h"

// Forward declaration

namespace AthExThinning {

class CreateData : public AthAlgorithm
{ 

  /////////////////////////////////////////////////////////////////// 
  // Public methods: 
  /////////////////////////////////////////////////////////////////// 
 public: 

  /// Constructor
  using AthAlgorithm::AthAlgorithm;

  // Athena algorithm's Hooks
  virtual StatusCode  initialize();
  virtual StatusCode  execute(const EventContext& ctx);
  virtual StatusCode  finalize();

  /////////////////////////////////////////////////////////////////// 
  // Protected methods: 
  /////////////////////////////////////////////////////////////////// 
 protected: 

  /// make data for a test
  StatusCode makeData( const std::string& testName );

  /////////////////////////////////////////////////////////////////// 
  // Protected data: 
  /////////////////////////////////////////////////////////////////// 
 protected: 

  /// list of test-names to create data for (default: test1,test2,test3)
  Gaudi::Property<std::vector<std::string>> m_testNames
  { this, "TestNames", {"test1", "test2", "test3"},
    "list of test-names to create data for (default: test1,test2,test3)" };

  // Containers
  
  /// Particles output location
  StringProperty m_particlesOutputName
  { this, "ParticlesOutput", "Particles", "Output location of the particles" };

  /// Number of particles to generate
  UnsignedIntegerProperty m_nbrParticles
  { this, "NbrOfParticles", 10, "Number of particles to create" };

  /// Decay object output location
  StringProperty m_decayOutputName
  { this, "DecayOutput", "TwoBodyDecay", "Output location of a 2-body decay" };

  /// Elephantino object output location
  StringProperty m_elephantinoOutputName
  { this, "ElephantinoOutput", "PinkElephantino",
    "Output location of an Elephantino with 4 legs" };


}; 

} //> end namespace AthExThinning

#endif //> ATHEXTHINNING_CREATEDATA_H
