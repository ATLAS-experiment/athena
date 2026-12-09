/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// HepMcFloatWriterTool.h 
// Header file for class HepMcFloatWriterTool
// Author: S.Binet<binet@cern.ch>
/////////////////////////////////////////////////////////////////// 
#ifndef MCPARTICLETOOLS_HEPMCFLOATWRITERTOOL_H 
#define MCPARTICLETOOLS_HEPMCFLOATWRITERTOOL_H 

// STL includes
#include <string>
#include <iosfwd>

// FrameWork includes
#include "GaudiKernel/ServiceHandle.h"
#include "AthenaBaseComps/AthAlgTool.h"

// McParticleKernel includes
#include "TruthIO/IIOHepMcTool.h"

// Forward declaration
#include "AtlasHepMC/GenEvent_fwd.h"

class HepMcFloatWriterTool : public extends<AthAlgTool, IIOHepMcTool>
{ 

 public: 

  /// Constructor with parameters:
  HepMcFloatWriterTool( const std::string& type, const std::string& name,  const IInterface* parent );

  /// Destructor: 
  virtual ~HepMcFloatWriterTool(); 

  // Athena algorithm's Hooks
  StatusCode  initialize();
  StatusCode  execute();
  StatusCode  finalize();

  /** Process the @c HepMC::GenEvent through the I/O backend.
   */
  StatusCode write( const HepMC::GenEvent* evt );

 protected: 

  /** Default constructor: 
   */
  HepMcFloatWriterTool();

  /** @brief Method to configure the back-end to write out the
   *  @c HepMC::GenEvent.
   */
  void setupBackend( Gaudi::Details::PropertyBase& ioBackendURL );

 protected: 

  /** URL of the I/O back-end (only "ASCII" for now...) glued with
   *  the name of the output file name.
   *  Ex: \"ascii:/home/foo/hepmc.txt\"
   *  If no protocol separator ':' is found, fallback is "ASCII"
   */
  StringProperty m_ioBackendURL{this, "Output", "ascii:hepmc.genevent.txt",
                                 "Name of the back-end we'll use to write out the HepMC::GenEvent."
                                 "\nEx: ascii:hepmc.genevent.txt"};

  /** Location of the @c McEventCollection to be written out
   *  If there is more than 1 @c HepMC::GenEvent in the @c McEventCollection
   *  we will send warning messages, and just write the first one.
   */
  StringProperty m_mcEventsName{this, "McEvents", "GEN_EVENT", "Input location of the McEventCollection to write out"};

  /** Abstract base class for the back-end
   */
  std::ostream* m_ioBackend{nullptr};
}; 

#endif //> MCPARTICLETOOLS_HEPMCFLOATWRITERTOOL_H
