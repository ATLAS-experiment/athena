/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef INDETSECVERTEXVALIDATION_PHYSVALSECVTXGM_H
#define INDETSECVERTEXVALIDATION_PHYSVALSECVTXGM_H

#include "GaudiKernel/ToolHandle.h"
#include "Gaudi/Property.h"
#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "AthenaMonitoringKernel/GenericMonitoringTool.h"
#include "StoreGate/ReadHandleKey.h"

#include "xAODTracking/VertexContainer.h"

class PhysValSecVtxGM : public AthReentrantAlgorithm {
 public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;
  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

 private:
  ToolHandle<GenericMonitoringTool> m_monTool{this, "MonTool", ""};

  SG::ReadHandleKey< xAOD::VertexContainer > m_vertexContainerKey
    {this, "VertexContainerKey", "VrtSecInclusive_SecondaryVertices",
     "Key of input vertices"};

  SG::ReadDecorHandleKey< xAOD::VertexContainer > m_trackPartLinksDecorKey
    {this, "TrackParticleLinksKey", m_vertexContainerKey, "trackParticleLinks"};
  SG::ReadDecorHandleKey< xAOD::VertexContainer > m_chi2DecorKey
    {this, "Chi2Key", m_vertexContainerKey, "chiSquared"};
  SG::ReadDecorHandleKey< xAOD::VertexContainer > m_nDoFDecorKey
    {this, "NumberDoFKey", m_vertexContainerKey, "numberDoF"};

};
  
#endif
