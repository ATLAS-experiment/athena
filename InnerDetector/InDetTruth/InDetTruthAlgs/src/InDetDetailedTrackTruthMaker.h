/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef INDETDETAILEDTRACKTRUTHMAKER_H
#define INDETDETAILEDTRACKTRUTHMAKER_H

#include <string>

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "GaudiKernel/ToolHandle.h"
#include "StoreGate/ReadHandle.h"
#include "StoreGate/WriteHandle.h"

#include "TrkTruthData/DetailedTrackTruthCollection.h"
#include "TrkTrack/TrackCollection.h"

#include "TrkToolInterfaces/IDetailedTrackTruthBuilder.h"

#include "TrkTruthData/PRD_MultiTruthCollection.h"

namespace InDet {

/**
 * This algorithm produces track truth data using InDet PRD truth collections.
 * Calls a DetailedTrackTruthBuilder tool that does the actual job.
 *
 * @author Andrei Gaponenko <agaponenko@lbl.gov>
 */

class InDetDetailedTrackTruthMaker : public AthReentrantAlgorithm  {

public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  virtual StatusCode initialize();
  virtual StatusCode execute(const EventContext &ctx) const;
  virtual StatusCode finalize();

private:
  // PRD inputs
  SG::ReadHandleKey<PRD_MultiTruthCollection> m_PRDTruthNamePixel{this, "TruthNamePixel", "PRD_MultiTruthPixel"};
  SG::ReadHandleKey<PRD_MultiTruthCollection> m_PRDTruthNameSCT{this, "TruthNameSCT", "PRD_MultiTruthSCT"};
  SG::ReadHandleKey<PRD_MultiTruthCollection> m_PRDTruthNameTRT{this, "TruthNameTRT", "PRD_MultiTruthTRT"};
  // Track input
  SG::ReadHandleKey<TrackCollection>          m_trackCollectionName{this, "TrackCollectionName", "Tracks"};

  // DetailedTrackTruthCollection output
  SG::WriteHandleKey<DetailedTrackTruthCollection> m_detailedTrackTruthName{this, "DetailedTrackTruthName", "DetailedTrackTruth"};

  // Tool Handle for truth tool
  PublicToolHandle<Trk::IDetailedTrackTruthBuilder> m_truthTool{this, "TruthTool", "Trk::DetailedTrackTruthBuilder"};

};


} // namespace InDet

#endif/*INDETDETAILEDTRACKTRUTHMAKER_H*/
