/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_VERSIONS_RPCRDO_V1_H
#define XAODMUONRAWDATA_VERSIONS_RPCRDO_V1_H

#include "xAODMuonRawData/versions/MuonRDO_v1.h"

namespace xAOD {

  /**
   * @brief Phase-II RPC RDO: PLACEHOLDER.
   *
   * The Phase-II RPC readout format is not defined yet: the class only fixes the technology and the
   * common fields (xAOD::MuonRDO_v1). The technology specific content, the aux container, the
   * container and the CLIDs will be added with the format.
   * It will replace RpcPadContainer (Run 3) and xAOD::NRPCRDO (BI RPC).
   */
  class RpcRDO_v1 : public MuonRDO_v1 {
   public:
    RpcRDO_v1() = default;
    virtual ~RpcRDO_v1() = default;

    TechnologyIndex technology() const override final { return TechnologyIndex::RPC; }
  };

}  // namespace xAOD

#endif  // XAODMUONRAWDATA_VERSIONS_RPCRDO_V1_H
