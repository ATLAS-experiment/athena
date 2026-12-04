/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// SCT Sensitive Detector Tool.
//

// class header
#include "SctSensorSDTool.h"

// package includes
#include "SctSensorSD.h"
#include "SctSensorGmxSD.h"

#include <GeoModelRead/ReadGeoModel.h>
#include "HitManagement/HitCollectionMap.h"
#include "InDetSimEvent/SiHitCollection.h"

// STL includes
#include <exception>

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

StatusCode SctSensorSDTool::SetupEvent(HitCollectionMap& hitCollections)
{
  hitCollections.Emplace<SiHitCollection>(m_outputCollectionNames[0]);
  return StatusCode::SUCCESS;
}

StatusCode SctSensorSDTool::Gather(HitCollectionMap& hitCollections)
{
  return hitCollections.Record<SiHitCollection>(m_outputCollectionNames[0]);
}

//....oooOO0OOooo........oooOO0OOooo........oooOO0OOooo........oooOO0OOooo......

G4VSensitiveDetector* SctSensorSDTool::makeSD() const
{
  ATH_MSG_DEBUG( "Initializing SD" );
  GeoModelIO::ReadGeoModel* sqlreader = nullptr;
  StatusCode sc = m_geoDbTagSvc.retrieve();
  if (sc.isFailure()) {
    msg(MSG::ERROR) << "Could not locate GeoDbTagSvc" << endmsg;
    }
  else {
      sqlreader = m_geoDbTagSvc->getSqliteReader();
  }

  if(m_isGmxSensor)
    {
      return new SctSensorGmxSD(name(), m_outputCollectionNames[0],sqlreader);
    }
  else
    {
      return new SctSensorSD(name(), m_outputCollectionNames[0]);
    }
}

