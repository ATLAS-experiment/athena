/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_VERSIONS_TGCRDO_V1_H
#define XAODMUONRAWDATA_VERSIONS_TGCRDO_V1_H

#include "xAODMuonRawData/versions/MuonRDO_v1.h"

namespace xAOD {

  /**
   * @brief Phase-II TGC RDO: PLACEHOLDER.
   *
   * The Phase-II TGC readout format is not defined yet: the class only fixes the technology and the
   * common fields (xAOD::MuonRDO_v1). The technology specific content, the aux container, the
   * container and the CLIDs will be added with the format. It will replace
   * TgcRdoContainer (Muon::TgcRawData).
   */
  class TgcRDO_v1 : public MuonRDO_v1 {
   public:
    TgcRDO_v1() = default;
    virtual ~TgcRDO_v1() = default;

    TechnologyIndex technology() const override final { return TechnologyIndex::TGC; }
  };

}  // namespace xAOD

#endif  // XAODMUONRAWDATA_VERSIONS_TGCRDO_V1_H
