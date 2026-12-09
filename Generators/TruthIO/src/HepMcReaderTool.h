/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// HepMcReaderTool.h 
// Header file for class HepMcReaderTool
// Author: S.Binet<binet@cern.ch>
/////////////////////////////////////////////////////////////////// 
#ifndef MCPARTICLETOOLS_HEPMCREADERTOOL_H 
#define MCPARTICLETOOLS_HEPMCREADERTOOL_H 1

// STL includes
#include <string>

// FrameWork includes
#include "GaudiKernel/ServiceHandle.h"
#include "AthenaBaseComps/AthAlgTool.h"

// McParticleKernel includes
#include "TruthIO/IIOHepMcTool.h"

// Forward declaration
#include "AtlasHepMC/GenEvent_fwd.h"
#include "AtlasHepMC/IO_GenEvent.h"


class HepMcReaderTool : public extends<AthAlgTool, IIOHepMcTool>
{ 

 public: 

  /// Constructor with parameters: 
  HepMcReaderTool( const std::string& type, const std::string& name,  const IInterface* parent );

  /// Destructor: 
  virtual ~HepMcReaderTool(); 

  // Athena algorithm's Hooks
  StatusCode  initialize();
  StatusCode  execute();
  StatusCode  finalize();

  /** Process the @c HepMC::GenEvent through the I/O frontend.
   */
  StatusCode read( HepMC::GenEvent* evt );

 protected: 

  /** Default constructor: 
   */
  HepMcReaderTool();

  /** @brief Method to configure the front-end to read out the
   *  @c HepMC::GenEvent.
   */
  void setupFrontend( Gaudi::Details::PropertyBase& ioFrontendURL );

 protected: 

  /** URL of the I/O front-end (only "ASCII" for now...) glued with
   *  the name of the input file name.
   *  Ex: \"ascii:/home/foo/hepmc.txt\"
   *  If no protocol separator ':' is found, fallback is "ASCII"
   */
  StringProperty m_ioFrontendURL{this, "Input", "auto:hepmc.genevent.txt",
                                  "Name of the front-end we'll use to read in the HepMC::GenEvent.\nEx: ascii:hepmc.genevent.txt"};

  /** Location of the @c McEventCollection to be read out
   */
  StringProperty m_mcEventsOutputName{this, "McEventsOutput", "GEN_EVENT", "Output location of the McEventCollection to read out"};

  /** Abstract base class for the back-end
   */
  std::shared_ptr<HepMC3::Reader> m_ioFrontend{nullptr};

}; 
#endif //> MCPARTICLETOOLS_HEPMCREADERTOOL_H
