/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef CALOCALIBHITREC_ICALOCALIBCLUSTERTRUTHATTRIBUTERTOOL_H
#define CALOCALIBHITREC_ICALOCALIBCLUSTERTRUTHATTRIBUTERTOOL_H

#include "GaudiKernel/IAlgTool.h"
#include "GaudiKernel/EventContext.h"
#include "Identifier/Identifier.h"

//EDM Classes
#include "CaloSimEvent/CaloCalibrationHit.h"
#include "xAODCaloEvent/CaloCluster.h"
#include "xAODTruth/TruthParticle.h"

//c++ includes
#include <vector>
#include <map>
#include <utility>

/** Interface class tools calculating calibration hit truth information */

class ICaloCalibClusterTruthAttributerTool : virtual public IAlgTool {

public:
  /** This calculates the truth energies of N leading truth particles in a topocluster */
  virtual StatusCode calculateTruthEnergies(const EventContext& ctx
					    , const xAOD::CaloCluster& theCaloCluster
					    , unsigned int numTruthParticles
					    , const std::map<Identifier,std::vector<const CaloCalibrationHit*> >& identifierToCaloHitMap
					    , std::vector<std::pair<unsigned int, double > >& truthIDTrueCalHitEnergy) const = 0;

  DeclareInterfaceID(ICaloCalibClusterTruthAttributerTool,1,0);

};
#endif
