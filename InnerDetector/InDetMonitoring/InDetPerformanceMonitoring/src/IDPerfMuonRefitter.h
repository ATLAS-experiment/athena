/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef IDPerfMuonRefitterTER_H
#define IDPerfMuonRefitterTER_H

//==============================================================================
// Include files...
//==============================================================================

#include "AthenaBaseComps/AthAlgorithm.h"

#include "GaudiKernel/ToolHandle.h"
#include "egammaInterfaces/IegammaTrkRefitterTool.h"
#include "StoreGate/ReadHandleKey.h"
#include "xAODMuon/MuonContainer.h"

class IDPerfMuonRefitter : public AthAlgorithm
{
 public:
  // Constructors & destructors

  using AthAlgorithm::AthAlgorithm;

  ~IDPerfMuonRefitter();

  // Overriden class functions.
  virtual StatusCode initialize();
  virtual StatusCode execute(const EventContext& ctx);
  virtual StatusCode finalize();

 protected:

 private:

  /** @brief The track refitter */
  PublicToolHandle<IegammaTrkRefitterTool>  m_TrackRefitter1{this, "ReFitterTool1", "", "ToolHandle for track fitter implementation"};

  /** @brief The track refitter */
  PublicToolHandle<IegammaTrkRefitterTool>  m_TrackRefitter2{this, "ReFitterTool2", "", "ToolHandle for track fitter implementation"};


  StringProperty m_outputTracksName{this, "OutputTracksName", "IDMuonTracks"};


  int m_N_Muons{0};
  int m_N_MuonsRefit{0};
  int m_N_MuonRefitFailures{0};

  SG::ReadHandleKey<xAOD::MuonContainer> m_muonContainerKey
  { this, "MuonContainerKey", "Muons", "" };

};
//==============================================================================

#endif
