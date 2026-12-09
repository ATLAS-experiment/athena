/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef XAOD_ANALYSIS

#ifndef EVGENPRODTOOLS_EVGENOTFTOPUPSVC_H
#define EVGENPRODTOOLS_EVGENOTFTOPUPSVC_H

#include "AthenaBaseComps/AthService.h"
#include "GenInterfaces/IEvgenOTFTopUpSvc.h"
#include <string>

/// @brief Service to hold some information for topping up
///  algorithms that are running on the fly.  It's a bit tricky,
///  but this is mostly just a service for holding some numbers...
///
class EvgenOTFTopUpSvc : public extends<AthService, IEvgenOTFTopUpSvc> {
public:

  // Constructor and destructor
  using base_class::base_class;

  ~EvgenOTFTopUpSvc() {;} //!< Nothing to delete...

  // Standard sequence functions - don't actually need an excecute
  //  Could use init() as a chance to run OTF for the first time,
  //  but that applied to the OTF algorithm, not this service
  virtual StatusCode finalize() override;

  // Getters
  virtual long   getNPerFile()    const override { return m_nPerFile; }
  virtual long   getNUsedSoFar()  const override { return m_nUsedSoFar; }
  virtual double getEfficiency()  const override { return m_efficiency; }
  virtual bool   getNewFileFlag() const override { return m_newFileFlag; }

  // Setters - first for Pythia/Herwig to call when they use up events
  virtual void   usedEvents() override { ++m_nUsedSoFar; }
  virtual void   usedEvents( const int n ) override { m_nUsedSoFar+=n; }

  // New file created by the OTF generator algorithm
  virtual void   newFile( std::string& s ) override
  { ++m_nIterations; m_newFileFlag=true; m_newFileName=s; m_nUsedSoFar=0; }

  // New file grabbed by the showering generator
  virtual const std::string& getFile() override
  { m_newFileFlag=false; return m_newFileName; }

private:

  Gaudi::Property<bool> m_execDuringInit{this, "ExecDuringInit", false, "Execute OTF algorithm during intialize"};
  Gaudi::Property<long> m_nPerFile{this, "NPerFile", long(5000./0.9), "Number of events to make per file with OTF algorithm"};
  long        m_nUsedSoFar{0};  //!< Number of events used so far by Pythia/Herwig  (counter)
  Gaudi::Property<double> m_efficiency{this, "Efficiency", 0.9, "Estimate of Pythia/Herwig matching efficiency and filter efficiency"};
  bool        m_newFileFlag{false};  //!< Just produced a new file with the OTF generator
  Gaudi::Property<std::string> m_newFileName{this, "NewFileName", "events.lhe", "Please that the new OTF events went"};

  long        m_nTotal{0};       //!< Book-keeping: total number of generated events
  long        m_nIterations{0};  //!< Book-keeping: total number of OTF iterations
};

#endif

#endif
