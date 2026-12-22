/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#if defined(FLATTEN) && defined(__GNUC__)
// Avoid warning in dbg build
#pragma GCC optimize "-fno-var-tracking-assignments"
#endif

#include "src/GbtsSeedingTool.h"

#include "Acts/Seeding/GbtsSeedFit.hpp"

#include "CxxUtils/inline_hints.h"

#include <algorithm>
#include <fstream>
#include <memory>
#include <unordered_map>
#include <utility>

namespace ActsTrk {

  GbtsSeedingTool::GbtsSeedingTool(const std::string& type,
    const std::string& name,
    const IInterface* parent)
    : base_class(type, name, parent)
  {}

  StatusCode GbtsSeedingTool::initialize() {
    ATH_CHECK(m_layerTool.retrieve());
    ATH_MSG_DEBUG("Initializing " << name() << "...");

    // Make the logger And Propagate to ACTS routines
    m_logger = makeActsAthenaLogger(this, "Acts");

    if (m_minZ0.value() >= m_maxZ0.value()) {
      ATH_MSG_ERROR("Empty z0 window: minZ0 " << m_minZ0.value() << " >= maxZ0 " << m_maxZ0.value());
      return StatusCode::FAILURE;
    }

    // etaMin,etaMax,zMin,zMax
    m_internalRoi.emplace(-4.5, 4.5, m_minZ0.value(), m_maxZ0.value());

    ATH_CHECK( prepareConfiguration());
    printGbtsConfig();

    // The layer tool builds the GBTS layers, in dense layer index order, and
    // knows which layer each module hash belongs to and what it is made of.
    const std::vector<Acts::Experimental::GbtsLayerDescription>& layers =
      m_layerTool->layerDescriptions();

    m_pixelHashToLayer = &m_layerTool->pixelLayers();
    m_stripHashToLayer = &m_layerTool->stripLayers();

    if (!m_usePixelLayers && !m_useStripLayers) {
      ATH_MSG_ERROR("Neither pixel nor strip layers are enabled, there is "
                    "nothing to seed on.");
      return StatusCode::FAILURE;
    }

    std::vector<Acts::Experimental::GbtsBinConnection> connections;
    float etaBinWidth = 0.0f;
    ATH_CHECK(m_layerTool->readConnections(layers, connections, etaBinWidth, m_connectorInputFile.value(), m_usePixelLayers, m_useStripLayers));

    // The seed level is set per connection. LRT mode and addTriplets both
    // accept a triplet with no confirmation, so they lower it to 2.
    if (m_LRTmode || m_addTriplets) {
      for (Acts::Experimental::GbtsBinConnection& connection : connections) {
        connection.minSeedLevel = Acts::Experimental::GbtsBinConnection::kSmallestMinSeedLevel;
      }
    }

    // option that allows for adding custom eta binning (default is at 0.2)
    if (m_etaBinWidthOverride.value() != 0.0f) {
      etaBinWidth = m_etaBinWidthOverride.value();
    }

    // the layer pairs carry the tau ratio cut of the triplets they make
    Acts::Experimental::GbtsAdaptiveTauRatioCuts tauRatioCuts;
    tauRatioCuts.tauRatioCut = m_tauRatioCut;
    tauRatioCuts.tauRatioCorr = m_useAdaptiveCuts ? m_tauRatioCorr.value() : 0.0f;
    Acts::Experimental::assignAdaptiveTauRatioCuts(connections, layers, tauRatioCuts);

    // the cluster width cuts are the only user of the tau lookup table
    if (m_finderCfg.useClusterWidthCuts) {
      ATH_CHECK(readTauLookupTable(m_finderCfg.tauLookupTable));
    }

    // one z0 window for the eta bins, the doublet cut and the tracking filter
    const Acts::Experimental::GbtsZ0Range z0Range{
      .min = m_minZ0.value(), .max = m_maxZ0.value()};

    // create geoemtry object that holds allowed pairing of allowed eta regions in each layer
    // holds all geometry information (m_layergeomtry and connection table)
    auto gbtsGeo = std::make_shared<Acts::Experimental::GbtsGeometry>(
      layers, connections, etaBinWidth, z0Range, logger());

    m_finder = Acts::Experimental::GraphBasedTrackSeeder(
      Acts::Experimental::GraphBasedTrackSeeder::DerivedConfig(m_finderCfg),
      gbtsGeo, logger().cloneWithSuffix("gbtsFinder"));

    m_graphBuilder.emplace(m_graphCfg, gbtsGeo,
      logger().cloneWithSuffix("gbtsGraphBuilder"));

    m_filter = Acts::Experimental::GbtsTrackingFilter(m_filterCfg, gbtsGeo,
      m_graphCfg.minPt);

    return StatusCode::SUCCESS;
  }

  ATH_FLATTEN
  StatusCode GbtsSeedingTool::createSeeds(
    const EventContext& ctx,
    const std::vector<const xAOD::SpacePointContainer*>& spacePointCollections,
    const Eigen::Vector3f& beamSpotPos, float bFieldInZ,
    ActsTrk::SeedContainer& seedContainer) const
  {
    // to avoid compile issues with unused veriables 
    (void) ctx;

    const Acts::Experimental::GraphBasedTrackSeeder::Options options{
      .bFieldInZ = bFieldInZ};


    std::vector<const xAOD::SpacePoint*> tmpSpacePoints;

    // add spacepoint pointers to singel container, this makes indexing them easier 
    for (const xAOD::SpacePointContainer* spacePoints : spacePointCollections) {
      for (const xAOD::SpacePoint* sp : *spacePoints) {
        tmpSpacePoints.emplace_back(sp);
      }
    }


    // create the node storage and fill it from the xAOD space points
    Acts::Experimental::GbtsNodeStorage nodeStorage = m_finder->makeNodeStorage();

    // node positions are relative to the beam spot in x and y if the correction is on
    const float offsetX = m_beamSpotCorrection ? beamSpotPos[0] : 0.0f;
    const float offsetY = m_beamSpotCorrection ? beamSpotPos[1] : 0.0f;

    std::size_t nPixelNodes = 0;
    std::size_t nStripNodes = 0;

    // space points GBTS has no layer for, counted rather than reported per
    // space point: the loop runs over the whole event
    std::size_t nUnmappedHashes = 0;
    std::size_t nUngroupedModules = 0;

    // add spacepoints to node storage
    for(std::size_t idx = 0; idx < tmpSpacePoints.size(); ++idx){
      // obtain module hash for spacepoint
      const xAOD::SpacePoint* sp = tmpSpacePoints[idx];
      const std::vector<xAOD::DetectorIDHashType>& elementlist = sp->elementIdList();

      // a strip space point is made of one cluster on each side of a stereo pair
      const bool isPixel(elementlist.size() == 1);

      if (isPixel ? !m_usePixelLayers : !m_useStripLayers) {
        continue;
      }

      const std::vector<short>& hashToLayer =
        isPixel ? *m_pixelHashToLayer : *m_stripHashToLayer;
      const auto hash = static_cast<std::size_t>(elementlist[0]);
      if (hash >= hashToLayer.size()) [[unlikely]] {
        ++nUnmappedHashes;
        continue;
      }

      const short layer = hashToLayer[hash];
      if (layer == IGbtsLayerTool::kNoLayer) {
        // a wafer GBTS does not group into any of its layers
        ++nUngroupedModules;
        continue;
      }

      float clusterWidth = 0.0f;
      float localPositionY = 0.0f;
      if (m_finderCfg.useClusterWidthCuts && isPixel) {
        assert(dynamic_cast<const xAOD::PixelCluster*>(sp->measurements().front())!=nullptr);
        const xAOD::PixelCluster* pCL = static_cast<const xAOD::PixelCluster*>(sp->measurements().front());
        clusterWidth = pCL->widthInEta();
        localPositionY = pCL->localPosition<2>().y();
      }

      // the stereo pair of a strip space point, for the strip calibration in GBTS
      Acts::OuterStripSpacePointCalibrationDetails stripDetails{};
      const Acts::OuterStripSpacePointCalibrationDetails* strip = nullptr;
      if (!isPixel) {
        // topStripCenter is global, the node frame shifts only x and y
        Eigen::Map<Eigen::Vector3f>(stripDetails.outerCenter.data()) =
          sp->topStripCenter() - Eigen::Vector3f(offsetX, offsetY, 0.0f);
        Eigen::Map<Eigen::Vector3f>(stripDetails.innerToOuterSeparation.data()) =
          sp->stripCenterDistance();
        Eigen::Map<Eigen::Vector3f>(stripDetails.outerHalfVector.data()) =
          sp->topHalfStripLength() * sp->topStripDirection();
        Eigen::Map<Eigen::Vector3f>(stripDetails.innerHalfVector.data()) =
          sp->bottomHalfStripLength() * sp->bottomStripDirection();
        strip = &stripDetails;
      }

      const float x = static_cast<float>(sp->x()) - offsetX;
      const float y = static_cast<float>(sp->y()) - offsetY;
      const std::optional<std::uint32_t> bin = nodeStorage.insert(
        static_cast<Acts::SpacePointIndex>(idx), x, y,
        static_cast<float>(sp->z()), std::hypot(x, y), std::atan2(y, x),
        static_cast<Acts::Experimental::GbtsLayerIndex>(layer), clusterWidth,
        localPositionY, strip);

      if (bin.has_value()) {
        ++(isPixel ? nPixelNodes : nStripNodes);
      }
    }

    ATH_MSG_DEBUG("Inserted " << nPixelNodes << " pixel and " << nStripNodes
                  << " strip nodes; the graph "
                  << (nodeStorage.hasStrips() ? "carries" : "does not carry")
                  << " stereo pairs");

    if (nUnmappedHashes != 0) [[unlikely]] {
      ATH_MSG_WARNING(nUnmappedHashes << " space points sit on a wafer hash "
                      "outside the GBTS layer map and were dropped");
    }
    if (nUngroupedModules != 0) {
      ATH_MSG_DEBUG(nUngroupedModules << " space points sit on a wafer GBTS "
                    "does not group into a layer");
    }

    // order the nodes and build the derived per-node data
    nodeStorage.finalize();

    ATH_MSG_VERBOSE("Spacepoints successfully added to node storage");

    Acts::SeedContainer seeds;
    std::vector<std::optional<Acts::Experimental::GbtsSeedFit>> seedFits;
    m_finder->createSeeds(nodeStorage, m_internalRoi.value(), *m_graphBuilder,
      *m_filter, options, seeds, &seedFits);


    seedContainer.reserve(seedContainer.size() + seeds.size(), 7.0f);
    if (!m_useGbtsSeedParams || seedFits.size() != seeds.size()) {
      if (m_useGbtsSeedParams) {
        ATH_MSG_WARNING("The GBTS seeder produced " << seeds.size() << " seeds but " << seedFits.size() << " fits - fall back to using SPs");
      }
      // add seeds to the output container
      for (auto seed : seeds) {
        seedContainer.push_back(
          seed.asConst(),
          [&](const Acts::SpacePointIndex spIndex) {
            return tmpSpacePoints[spIndex];
          });
      }
    } else {
      // Free track parameters from the fit of the tracking filter, for the seed
      // parameter estimation. Seeds without a fit of their own (split off a
      // candidate) carry a zero q/p, which means "fit the space points".
      // The constant Bz passed to seeding is used for the q/p conversion, the
      // same field the graph building used for its pT and tau cuts
      // (the transverse field is neglected, as in bFieldMode=1).
      for (std::size_t i = 0; i < seeds.size(); ++i) {
        Acts::FreeVector freeParameters {seedFits[i] ? Acts::Experimental::freeParametersFromGbtsSeedFit(*seedFits[i])
                                                     : Acts::FreeVector::Zero()};
        seedContainer.push_back(
            seeds[i].spacePointIndices(),
            [&](const Acts::SpacePointIndex spIndex) {
              return tmpSpacePoints[spIndex];
            },
            seeds[i].quality(),
            seeds[i].vertexZ(),
            freeParameters);
      }
    }

    ATH_MSG_VERBOSE("Number of seeds created is " << seedContainer.size());
    return StatusCode::SUCCESS;
  }

  StatusCode GbtsSeedingTool::readTauLookupTable(
    Acts::Experimental::GbtsTauLookupTable& tauLookupTable) const
  {
    std::ifstream lutStream(m_lutFile.value());
    if (!lutStream.is_open()) {
      ATH_MSG_ERROR("Cannot open the GBTS tau lookup table " << m_lutFile.value());
      return StatusCode::FAILURE;
    }

    tauLookupTable.clear();

    // the width is dropped: a row is located by index, one row per
    // tauLutBinWidth of cluster width, never searched
    float clusterWidth = 0.0f;
    Acts::Experimental::GbtsTauBounds bounds;
    while (lutStream >> clusterWidth >> bounds.minTau >> bounds.maxTau >>
           bounds.minTauNearEdge >> bounds.maxTauNearEdge) {
      tauLookupTable.push_back(bounds);
    }

    if (!lutStream.eof()) {
      // ended on a parse error, not on a clean end of file
      ATH_MSG_ERROR("Malformed GBTS tau lookup table " << m_lutFile.value());
      return StatusCode::FAILURE;
    }
    if (tauLookupTable.empty()) {
      ATH_MSG_ERROR("The GBTS tau lookup table " << m_lutFile.value() << " is empty");
      return StatusCode::FAILURE;
    }

    ATH_MSG_DEBUG("Read " << tauLookupTable.size() << " rows of the GBTS tau lookup table "
                  << m_lutFile.value());

    return StatusCode::SUCCESS;
  }

  StatusCode GbtsSeedingTool::prepareConfiguration() {
    m_finderCfg.useClusterWidthCuts = m_useML;
    m_graphCfg.minPt = m_minPt;
    m_finderCfg.nMaxPhiSlice = m_nMaxPhiSlice;
    m_graphCfg.useEtaBinning = m_useEtaBinning;
    m_graphCfg.doubletFilterRZ = m_doubletFilterRZ;
    m_graphCfg.minDeltaRadius = m_minDeltaRadius;
    m_graphCfg.maxEdgesPerSP = m_maxEdgesPerSP;
    m_graphCfg.tauRatioCut = m_tauRatioCut; 
    m_finderCfg.hitShareThreshold = m_hitShareThreshold;
    m_finderCfg.maxEndcapClusterWidth = m_maxEndcapClusterwidth;
    m_graphCfg.d0Max = m_d0Max;

    m_graphCfg.validateTriplets = m_validateTriplets;
    m_graphCfg.cutDPhiMax = m_cutDPhiMax;
    // the property is on dphi/dr, half the curvature that ACTS cuts on
    m_graphCfg.maxDeltaCurvature = 2 * m_cutDCurvMax.value();
    m_graphCfg.maxOuterRadius = m_maxOuterRadius;

    m_filterCfg.sigmaTransverse = m_sigmaX;
    m_filterCfg.sigmaLongitudinal = m_sigmaY;
    m_filterCfg.weightTransverse = m_weightX;
    m_filterCfg.weightLongitudinal = m_weightY;
    m_filterCfg.maxDChi2Transverse = m_maxDChi2X;
    m_filterCfg.maxDChi2Longitudinal = m_maxDChi2Y;
    m_filterCfg.addHit = m_addHit;

    return StatusCode::SUCCESS;
  }

  // called in initialise, used to make sure all config settings look sensible
void GbtsSeedingTool::printGbtsConfig() const {
  ATH_MSG_DEBUG("===== GBTS finder config =====");
  ATH_MSG_DEBUG( "beamSpotCorrection: " << m_beamSpotCorrection.value());
  ATH_MSG_DEBUG( "connectorInputFile: " << m_connectorInputFile.value());
  ATH_MSG_DEBUG( "lutInputFile: " << m_lutFile.value());
  ATH_MSG_DEBUG( "LRTmode: " << m_LRTmode.value());
  ATH_MSG_DEBUG( "useStripConnections: " << m_stripConnections.value());
  ATH_MSG_DEBUG( "useClusterWidthCuts: " << m_finderCfg.useClusterWidthCuts);
  ATH_MSG_DEBUG( "tauRatioCut: " << m_graphCfg.tauRatioCut);
  ATH_MSG_DEBUG( "tauRatioCorr: " << m_tauRatioCorr.value());
  ATH_MSG_DEBUG( "etaBinWidthOverride: " << m_etaBinWidthOverride.value());
  ATH_MSG_DEBUG( "nMaxPhiSlice: " << m_finderCfg.nMaxPhiSlice);
  ATH_MSG_DEBUG( "minPt: " << m_graphCfg.minPt);
  ATH_MSG_DEBUG( "useEtaBinning: " << m_graphCfg.useEtaBinning);
  ATH_MSG_DEBUG( "doubletFilterRZ: " << m_graphCfg.doubletFilterRZ);
  ATH_MSG_DEBUG( "maxEdgesPerSP: " << m_graphCfg.maxEdgesPerSP);
  ATH_MSG_DEBUG( "minDeltaRadius: " << m_graphCfg.minDeltaRadius);
  ATH_MSG_DEBUG( "hitShareThreshold: " << m_finderCfg.hitShareThreshold);
  ATH_MSG_DEBUG( "maxEndcapClusterWidth: " << m_finderCfg.maxEndcapClusterWidth);
  ATH_MSG_DEBUG( "d0Max: " << m_graphCfg.d0Max);
  ATH_MSG_DEBUG("maxZ0: " << m_maxZ0.value());
  ATH_MSG_DEBUG("minZ0: " << m_minZ0.value());
  ATH_MSG_DEBUG( "validateTriplets: " << m_graphCfg.validateTriplets);
  ATH_MSG_DEBUG( "useAdaptiveCuts: " << m_useAdaptiveCuts.value());
  ATH_MSG_DEBUG( "addTriplets: " << m_addTriplets.value());
  ATH_MSG_DEBUG("cutDphiMax: " << m_graphCfg.cutDPhiMax);
  ATH_MSG_DEBUG("maxDeltaCurvature: " << m_graphCfg.maxDeltaCurvature);
  ATH_MSG_DEBUG("maxOuterRadius: " << m_graphCfg.maxOuterRadius);

  ATH_MSG_DEBUG("===== GBTS filter config =====");
  ATH_MSG_DEBUG( "sigmaTransverse: " << m_filterCfg.sigmaTransverse);
  ATH_MSG_DEBUG( "sigmaLongitudinal: " << m_filterCfg.sigmaLongitudinal);
  ATH_MSG_DEBUG( "weightTransverse: " << m_filterCfg.weightTransverse);
  ATH_MSG_DEBUG( "weightLongitudinal: " << m_filterCfg.weightLongitudinal);
  ATH_MSG_DEBUG( "maxDChi2Transverse: " << m_filterCfg.maxDChi2Transverse);
  ATH_MSG_DEBUG( "maxDChi2Longitudinal: " << m_filterCfg.maxDChi2Longitudinal);
  ATH_MSG_DEBUG( "addHit: " << m_filterCfg.addHit);
}

} // namespace ActsTrk
