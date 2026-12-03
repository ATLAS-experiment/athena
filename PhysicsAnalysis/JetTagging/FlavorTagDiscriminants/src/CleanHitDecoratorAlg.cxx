/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "FlavorTagDiscriminants/CleanHitDecoratorAlg.h"

#include "StoreGate/ReadHandle.h"
#include "StoreGate/ReadDecorHandle.h"
#include "StoreGate/WriteDecorHandle.h"

#include "AthContainers/AuxElement.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>

namespace {

  struct HitPos {
    float z;
    float phi;
    unsigned long deid;
    int layer;
  };

  inline float deltaPhi(const HitPos& a, const HitPos& b) {
    float d = b.phi - a.phi;
    if (d > M_PI) d -= 2*M_PI;
    else if (d <= -M_PI) d += 2*M_PI;
    return d;
  }

  template <class HitElem_t, class HitCont_t>
  inline bool isGoodHit(
    const HitElem_t* h,
    const SG::ReadDecorHandle<HitCont_t, char>& isFakeHandle,
    const SG::ReadDecorHandle<HitCont_t, int>& hasBSErrHandle,
    const SG::ReadDecorHandle<HitCont_t, int>& DCSStateHandle) {
    if (isFakeHandle(*h)) return false;
    if (hasBSErrHandle(*h)) return false;
    if (DCSStateHandle(*h)) return false;
    return true;
  }

}

namespace FlavorTagDiscriminants {

  template <class HitCont_t>
  CleanHitDecoratorBaseAlg<HitCont_t>::CleanHitDecoratorBaseAlg(const std::string& name, ISvcLocator* svcLoc)
    : AthReentrantAlgorithm(name, svcLoc) {}

  template <class HitCont_t>
  StatusCode CleanHitDecoratorBaseAlg<HitCont_t>::initialize() {
    ATH_MSG_DEBUG("Initializing " << name());

    ATH_CHECK(m_hitContainer.initialize());

    ATH_CHECK(m_cleanHitKey.initialize());

    // The goodness decorations exist only on pixel hits
    ATH_CHECK(m_isFakeKey.initialize(!m_isSCT));
    ATH_CHECK(m_hasBSErrKey.initialize(!m_isSCT));
    ATH_CHECK(m_DCSStateKey.initialize(!m_isSCT));

    // The geometry and vertex inputs are read only by the overlap removal
    ATH_CHECK(m_vertex.initialize(m_doOverlapRemoval));
    ATH_CHECK(m_becKey.initialize(m_doOverlapRemoval));
    ATH_CHECK(m_deidKey.initialize(m_doOverlapRemoval));
    ATH_CHECK(m_layerKey.initialize(m_doOverlapRemoval));

    return StatusCode::SUCCESS;
  }

  template <class HitCont_t>
  StatusCode CleanHitDecoratorBaseAlg<HitCont_t>::execute(const EventContext& ctx) const {
    using HitElem_t = typename HitCont_t::base_value_type;

    // Read hits
    SG::ReadHandle<HitCont_t> hits(m_hitContainer, ctx);
    if (!hits.isValid()) {
      ATH_MSG_ERROR("Failed to retrieve " << m_hitContainer.key());
      return StatusCode::FAILURE;
    }

    // Decoration handle
    SG::WriteDecorHandle<HitCont_t, int>
      cleanDeco(m_cleanHitKey, ctx);

    std::optional<SG::ReadDecorHandle<HitCont_t, char>>
      isFakeHandle;
    std::optional<SG::ReadDecorHandle<HitCont_t, int>>
      hasBSErrHandle;
    std::optional<SG::ReadDecorHandle<HitCont_t, int>>
      DCSStateHandle;
    if (!m_isSCT) {
      isFakeHandle.emplace(m_isFakeKey, ctx);
      hasBSErrHandle.emplace(m_hasBSErrKey, ctx);
      DCSStateHandle.emplace(m_DCSStateKey, ctx);
    }

    // Without overlap removal the flag depends only on the hit itself, so neither
    // the geometry, the vertex, nor the ordering is needed
    if (!m_doOverlapRemoval) {
      for (const HitElem_t* hit : *hits) {
        cleanDeco(*hit) =
          (m_isSCT || isGoodHit(hit, *isFakeHandle, *hasBSErrHandle, *DCSStateHandle)) ? 1 : 0;
      }
      return StatusCode::SUCCESS;
    }

    // Read the primary vertex position
    SG::ReadHandle<xAOD::VertexContainer> vertices(m_vertex, ctx);
    if (!vertices.isValid()) {
      ATH_MSG_ERROR("Failed to retrieve " << m_vertex.key());
      return StatusCode::FAILURE;
    }

    Amg::Vector3D vx3(0, 0, 0);
    for (const xAOD::Vertex* vx : *vertices) {
      if (vx->vertexType() == xAOD::VxType::PriVtx) {
        vx3 = Amg::Vector3D(vx->x(), vx->y(), vx->z());
        break;
      }
    }

    SG::ReadDecorHandle<HitCont_t, int>
      becHandle(m_becKey, ctx);
    SG::ReadDecorHandle<HitCont_t, unsigned long>
      deidHandle(m_deidKey, ctx);
    SG::ReadDecorHandle<HitCont_t, int>
      layerHandle(m_layerKey, ctx);

    // Sort the hits by increasing |z| relative to the primary vertex
    std::vector<std::pair<float, const HitElem_t*>> hits_sorted;
    hits_sorted.reserve(hits->size());

    for (const HitElem_t* hit : *hits) {
      const float absZSort = std::abs((hit->globalPosition().template cast<double>() - vx3).z());
      hits_sorted.emplace_back(absZSort, hit);
    }

    std::ranges::sort(hits_sorted);

    std::vector<std::vector<HitPos>> savedHits;

    for (const auto& [absZ, hit] : hits_sorted) {

      int cleanFlag = 1;

      // Extract geometry
      const Amg::Vector3D v = hit->globalPosition().template cast<double>();
      HitPos hp;
      hp.z = v.z();
      hp.phi = v.phi();
      hp.deid = deidHandle(*hit);
      hp.layer = layerHandle(*hit);

      const bool isBarrel = (becHandle(*hit) == 0);

      // Overlap evaluation
      const float dZcut   = 20.f;
      const float dPhicut = isBarrel ? 0.004f : std::numeric_limits<float>::max();

      if (static_cast<size_t>(hp.layer) >= savedHits.size()) {
        savedHits.resize(hp.layer + 1);
      }

      auto& layerHits = savedHits[hp.layer];

      for (const HitPos& prev : layerHits) {

        // Skip hits from the same module
        if (prev.deid == hp.deid)
          continue;

        const float dphi = std::abs(deltaPhi(prev, hp));
        const float dz   = std::abs(prev.z - hp.z);

        if (dphi < dPhicut && dz < dZcut) {
          cleanFlag = 0;
          break;
        }
      }

      // Mark bad hits
      if (!m_isSCT && !isGoodHit(hit, *isFakeHandle, *hasBSErrHandle, *DCSStateHandle)) {
        cleanFlag = 0;
      }

      // Write decoration
      cleanDeco(*hit) = cleanFlag;

      // Save for next comparisons
      layerHits.push_back(hp);
    }

    return StatusCode::SUCCESS;
  }

  // Explicit instantiation for the two hit container types
  template class CleanHitDecoratorBaseAlg<xAOD::TrackMeasurementValidationContainer>;
  template class CleanHitDecoratorBaseAlg<xAOD::SpacePointContainer>;

}
