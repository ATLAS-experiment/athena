/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "WriteTrackingGeometry.h"

// ATHENA
#include "ActsInterop/Logger.h"

// PACKAGE

#include "ActsPlugins/Json/TrackingGeometryJsonConverter.hpp"
#include "Acts/Geometry/Portal.hpp"
#include "Acts/Geometry/TrackingGeometry.hpp"
#include "Acts/Geometry/TrackingGeometryVisitor.hpp"

// STL
#include <fstream>
#include <iostream>
#include <map>
#include <string>

namespace ActsTrk{

StatusCode WriteTrackingGeometry::initialize() {
  ATH_MSG_INFO("initializing");

  ATH_CHECK(m_trackingGeometrySvc.retrieve());
  ATH_CHECK(m_ctxProvider.initialize());

  return StatusCode::SUCCESS;
}

StatusCode WriteTrackingGeometry::execute(const EventContext& ctx)  {

  if (m_dumped) {
    return StatusCode::SUCCESS;
  }
  std::ofstream outFile{m_outFile};
  if (!outFile.good()) {
    ATH_MSG_FATAL("Failed to open "<<m_outFile);
    return StatusCode::FAILURE;
  }


  m_dumped = true;
  
  /// Define the tacking geometry context
  const Acts::GeometryContext tgContext = m_ctxProvider.getGeometryContext(ctx);

  using Config_t  = Acts::TrackingGeometryJsonConverter::Config;
  
  Config_t cfg = Config_t::defaultConfig();

  Acts::TrackingGeometryJsonConverter converter{std::move(cfg),  makeActsAthenaLogger(this, name())};


  const Acts::TrackingGeometry& trackingGeometry = *m_trackingGeometrySvc->trackingGeometry();
  nlohmann::json trackGeo = converter.toJson(tgContext, trackingGeometry);

  /// The converter does not write the portal tags: list them with the geometry ID of the portal surface
  struct PortalTagCollector final : public Acts::TrackingGeometryVisitor {
    std::map<std::string, Acts::GeometryIdentifier> tags{};
    void visitPortal(const Acts::Portal& portal) override {
      for (const std::string& tag : portal.tags()) {
        tags.emplace(tag, portal.surface().geometryId());
      }
    }
  } tagCollector{};
  trackingGeometry.apply(tagCollector);
  nlohmann::json portalTags = nlohmann::json::array();
  for (const auto& [tag, geoId] : tagCollector.tags) {
    portalTags.push_back({{"tag", tag}, {"geo_id", geoId.value()}});
    ATH_MSG_DEBUG("Portal tag "<<tag<<": "<<geoId);
  }
  trackGeo["portal_tags"] = std::move(portalTags);
  ATH_MSG_INFO("Write "<<tagCollector.tags.size()<<" portal tags");

  outFile<<trackGeo.dump(4);

  ATH_MSG_INFO("Dump tracking geometry JSON: "<<m_outFile);
  
  return StatusCode::SUCCESS;
}


}