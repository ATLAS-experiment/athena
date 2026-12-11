/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "SpacePointTruthDecoratorAlg.h"

#include "AthContainers/Accessor.h"
#include "AthLinks/ElementLink.h"
#include "GeneratorObjects/HepMcParticleLink.h"
#include "InDetPrepRawData/SiCluster.h"
#include "StoreGate/ReadHandle.h"
#include "StoreGate/WriteDecorHandle.h"
#include "TrkSpacePoint/SpacePointCollection.h"
#include "TrkSpacePoint/SpacePointOverlapCollection.h"

#include <algorithm>

namespace InDet {

  StatusCode SpacePointTruthDecoratorAlg::initialize() {
    ATH_CHECK(m_pixelSPKey.initialize());
    ATH_CHECK(m_stripSPKey.initialize());
    ATH_CHECK(m_overlapSPKey.initialize());
    ATH_CHECK(m_pixelSDOKey.initialize());
    ATH_CHECK(m_stripSDOKey.initialize());
    ATH_CHECK(m_pixelDecorKey.initialize());
    ATH_CHECK(m_stripDecorKey.initialize());
    ATH_CHECK(m_overlapDecorKey.initialize());
    return StatusCode::SUCCESS;
  }

  void SpacePointTruthDecoratorAlg::addUniqueIDs(const SiCluster* cluster,
                                                 const InDetSimDataCollection& sdo,
                                                 std::vector<int>& ids) {
    if (!cluster) return;
    for (const Identifier& rdo : cluster->rdoList()) {
      const auto pos = sdo.find(rdo);
      if (pos == sdo.end()) continue;
      for (const auto& deposit : pos->second.getdeposits()) {
        const int id = deposit.first.id();
        if (std::find(ids.begin(), ids.end(), id) == ids.end()) ids.push_back(id);
      }
    }
  }

  StatusCode SpacePointTruthDecoratorAlg::execute(const EventContext& ctx) const {
    using Link = ElementLink<::SpacePointCollection>;
    using OverlapLink = ElementLink<::SpacePointOverlapCollection>;
    static const SG::ConstAccessor<Link> pixelLink("pixelSpacePointLink");
    static const SG::ConstAccessor<Link> stripLink("sctSpacePointLink");
    static const SG::ConstAccessor<OverlapLink> overlapLink("stripOverlapSpacePointLink");

    // One container: a pixel space point has one cluster, a strip space point
    // the two clusters of its pair.
    auto decorate = [&](const SG::ReadHandleKey<xAOD::SpacePointContainer>& spKey,
                        const SG::ReadHandleKey<InDetSimDataCollection>& sdoKey,
                        const SG::WriteDecorHandleKey<xAOD::SpacePointContainer>& decorKey,
                        const auto& link) -> StatusCode {
      SG::ReadHandle<xAOD::SpacePointContainer> sps(spKey, ctx);
      SG::ReadHandle<InDetSimDataCollection> sdo(sdoKey, ctx);
      ATH_CHECK(sps.isValid());
      ATH_CHECK(sdo.isValid());
      SG::WriteDecorHandle<xAOD::SpacePointContainer, std::vector<int>> decor(decorKey, ctx);
      for (const xAOD::SpacePoint* sp : *sps) {
        std::vector<int> ids;
        if (link.isAvailable(*sp) && link(*sp).isValid()) {
          const auto clusters = (*link(*sp))->clusterList();
          addUniqueIDs(static_cast<const SiCluster*>(clusters.first), *sdo, ids);
          addUniqueIDs(static_cast<const SiCluster*>(clusters.second), *sdo, ids);
        }
        decor(*sp) = std::move(ids);
      }
      return StatusCode::SUCCESS;
    };

    ATH_CHECK(decorate(m_pixelSPKey, m_pixelSDOKey, m_pixelDecorKey, pixelLink));
    ATH_CHECK(decorate(m_stripSPKey, m_stripSDOKey, m_stripDecorKey, stripLink));
    ATH_CHECK(decorate(m_overlapSPKey, m_stripSDOKey, m_overlapDecorKey, overlapLink));
    return StatusCode::SUCCESS;
  }

}  // namespace InDet
