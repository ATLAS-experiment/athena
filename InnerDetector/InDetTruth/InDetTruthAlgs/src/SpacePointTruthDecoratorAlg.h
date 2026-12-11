/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef INDETTRUTHALGS_SPACEPOINTTRUTHDECORATORALG_H
#define INDETTRUTHALGS_SPACEPOINTTRUTHDECORATORALG_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "InDetSimData/InDetSimDataCollection.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/WriteDecorHandleKey.h"
#include "xAODInDetMeasurement/SpacePointContainer.h"

#include <vector>

namespace InDet {

  class SiCluster;

  /**
   * Decorates the xAOD pixel, strip and strip overlap space points with the unique IDs of
   * the truth particles that deposited energy in their clusters.
   *
   * The association goes through the SDO maps, which exist only during
   * reconstruction, so the algorithm runs there and the decoration carries
   * the truth to the AOD:
   *
   *   xAOD::SpacePoint -> Trk::SpacePoint -> InDet::SiCluster -> RDO
   *                    -> InDetSimDataCollection -> HepMcParticleLink::id()
   *
   * id() matches xAOD::TruthParticle::uid(). Every particle contributing to
   * a cluster is kept, and a strip space point collects both of its clusters.
   */
  class SpacePointTruthDecoratorAlg : public AthReentrantAlgorithm {
  public:
    using AthReentrantAlgorithm::AthReentrantAlgorithm;

    virtual StatusCode initialize() override;
    virtual StatusCode execute(const EventContext& ctx) const override;

  private:
    /// Adds the unique IDs of the particles behind one cluster to ids.
    static void addUniqueIDs(const SiCluster* cluster,
                             const InDetSimDataCollection& sdo,
                             std::vector<int>& ids);

    SG::ReadHandleKey<xAOD::SpacePointContainer> m_pixelSPKey{this,
        "PixelSpacePoints", "PixelSpacePoints", "xAOD pixel space points"};
    SG::ReadHandleKey<xAOD::SpacePointContainer> m_stripSPKey{this,
        "StripSpacePoints", "SCT_SpacePoints", "xAOD strip space points"};
    SG::ReadHandleKey<xAOD::SpacePointContainer> m_overlapSPKey{this,
        "OverlapSpacePoints", "OverlapSpacePoints", "xAOD strip overlap space points"};
    SG::ReadHandleKey<InDetSimDataCollection> m_pixelSDOKey{this,
        "PixelSDOMap", "PixelSDO_Map", "pixel SDO map"};
    SG::ReadHandleKey<InDetSimDataCollection> m_stripSDOKey{this,
        "StripSDOMap", "SCT_SDO_Map", "strip SDO map"};

    SG::WriteDecorHandleKey<xAOD::SpacePointContainer> m_pixelDecorKey{this,
        "PixelDecoration", m_pixelSPKey, "truthUniqueIDs",
        "truth unique IDs on the pixel space points"};
    SG::WriteDecorHandleKey<xAOD::SpacePointContainer> m_stripDecorKey{this,
        "StripDecoration", m_stripSPKey, "truthUniqueIDs",
        "truth unique IDs on the strip space points"};
    SG::WriteDecorHandleKey<xAOD::SpacePointContainer> m_overlapDecorKey{this,
        "OverlapDecoration", m_overlapSPKey, "truthUniqueIDs",
        "truth unique IDs on the strip overlap space points"};
  };

}  // namespace InDet

#endif
