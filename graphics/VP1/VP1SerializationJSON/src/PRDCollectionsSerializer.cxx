/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "VP1SerializationJSON/PRDCollectionsSerializer.h"

#include "JSONEventDataSerializer/PRDSerializer.h"
#include "TrkPrepRawData/PrepRawData.h"

namespace VP1SerializationJSON {

nlohmann::json serializePRDCollections(
    const std::vector<PRDCollection>& collections) {
  nlohmann::json result;
  result["Hits"] = nlohmann::json::object();
  for (const auto& collection : collections) {
    nlohmann::json hits = nlohmann::json::array();
    for (const Trk::PrepRawData* prd : collection.prds) {
      if (!prd)
        continue;
      nlohmann::json hit = JSON::serializePRD(*prd);
      hit["id"] = JSON::serializeIdentifier(prd->identify());
      hits.push_back(std::move(hit));
    }
    result["Hits"][collection.key] = std::move(hits);
  }
  return result;
}

nlohmann::json serializePRDEvent(
    const EventIdentity& event,
    const std::vector<PRDCollection>& collections) {
  nlohmann::json result = serializePRDCollections(collections);
  result.update(serializeEventMetadata(event));
  result["type"] = "eventData";
  return result;
}

nlohmann::json serializeEventMetadata(const EventIdentity& event) {
  return {{"type", "eventMetadata"},
          {"runNumber", event.runNumber},
          {"eventNumber", event.eventNumber},
          {"timestamp", event.timestamp},
          {"timestampSeconds", event.timestampSeconds},
          {"timestampNanoseconds", event.timestampNanoseconds}};
}

nlohmann::json serializeAvailablePRDCollections(
    const EventIdentity& event,
    const std::vector<PRDCollectionSummary>& collections) {
  nlohmann::json result = {
      {"type", "availableCollections"},
      {"runNumber", event.runNumber},
      {"eventNumber", event.eventNumber},
      {"collections", nlohmann::json::array()}};
  for (const PRDCollectionSummary& collection : collections) {
    result["collections"].push_back({
        {"key", collection.key},
        {"enabled", collection.enabled},
        {"loaded", collection.loaded},
        {"totalHits", collection.totalHits},
        {"visibleHits", collection.visibleHits}});
  }
  return result;
}

namespace {

nlohmann::json errorResponse(const PRDIdentity& request,
                             const char* code,
                             const char* message) {
  return {{"type", "error"},
          {"code", code},
          {"message", message},
          {"runNumber", request.event.runNumber},
          {"eventNumber", request.event.eventNumber},
          {"collection", request.collection},
          {"id", request.id}};
}

} // namespace

nlohmann::json serializePRDDetails(
    const EventIdentity& currentEvent,
    const std::vector<PRDCollection>& collections,
    const PRDIdentity& requested) {
  if (requested.event.runNumber != currentEvent.runNumber ||
      requested.event.eventNumber != currentEvent.eventNumber) {
    return errorResponse(requested, "staleEvent",
                         "The requested event is not loaded in VP1");
  }

  for (const PRDCollection& collection : collections) {
    if (collection.key != requested.collection)
      continue;
    for (const Trk::PrepRawData* prd : collection.prds) {
      if (prd != nullptr &&
          JSON::serializeIdentifier(prd->identify()) == requested.id) {
        return {{"type", "objectDetails"},
                {"runNumber", currentEvent.runNumber},
                {"eventNumber", currentEvent.eventNumber},
                {"collection", requested.collection},
                {"id", requested.id},
                {"details", JSON::serializePRDDetails(*prd)}};
      }
    }
    return errorResponse(requested, "hitNotFound",
                         "No PRD with this identifier is available");
  }
  return errorResponse(requested, "collectionNotFound",
                       "The requested PRD collection is not available");
}

} // namespace VP1SerializationJSON
