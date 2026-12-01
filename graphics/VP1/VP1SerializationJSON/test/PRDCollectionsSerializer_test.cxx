/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "VP1SerializationJSON/PRDCollectionsSerializer.h"

#include "InDetPrepRawData/PixelCluster.h"
#include "InDetPrepRawData/SiWidth.h"

// Athena optimized builds define NDEBUG; keep this test's checks active.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>

int main() {
  Identifier pixelIdentifier;
  pixelIdentifier.set_literal(Identifier::value_type{123456789});
  const InDet::PixelCluster pixel(
      pixelIdentifier, Amg::Vector2D::Zero(),
      Amg::Vector3D(1.25, -2.5, 3.75), {}, 0, {}, {}, InDet::SiWidth(),
      nullptr, Amg::MatrixX(), -1., -1., false, 0., 0.);

  const std::vector<VP1SerializationJSON::PRDCollection> collections{
      {"PixelClusters", {&pixel}}};

  const nlohmann::json expectedHit = {
      {"pos", {1.25, -2.5, 3.75}}, {"id", "0x75bcd15"}};
  nlohmann::json expected = {{"Hits", nlohmann::json::object()}};
  expected["Hits"]["PixelClusters"] =
      nlohmann::json::array({expectedHit});

  const nlohmann::json serialized =
      VP1SerializationJSON::serializePRDCollections(collections);
  if (serialized != expected) {
    std::cerr << "Unexpected PRD collection JSON\nExpected: "
              << expected.dump(2) << "\nActual: " << serialized.dump(2)
              << '\n';
  }
  assert(serialized == expected);
  assert(VP1SerializationJSON::serializePRDCollections({}) ==
         nlohmann::json({{"Hits", nlohmann::json::object()}}));

  const VP1SerializationJSON::EventIdentity event{
      "450000", "1234567890123456789",
      "2026-10-15T12:34:56.123456789Z", "1792067696", "123456789"};
  const nlohmann::json metadata =
      VP1SerializationJSON::serializeEventMetadata(event);
  assert(metadata["type"] == "eventMetadata");
  assert(metadata["runNumber"] == "450000");
  assert(metadata["eventNumber"] == "1234567890123456789");
  assert(metadata["timestamp"] == "2026-10-15T12:34:56.123456789Z");
  assert(metadata["timestampSeconds"] == "1792067696");
  assert(metadata["timestampNanoseconds"] == "123456789");

  const std::vector<VP1SerializationJSON::PRDCollectionSummary> summaries{
      {"PixelClusters", true, true, 5836, 3790},
      {"SCT_Clusters", false, false, 0, 0}};
  const nlohmann::json summaryMessage =
      VP1SerializationJSON::serializeAvailablePRDCollections(event, summaries);
  assert(summaryMessage["type"] == "availableCollections");
  assert(summaryMessage["runNumber"] == "450000");
  assert(summaryMessage["eventNumber"] == "1234567890123456789");
  assert(summaryMessage["collections"].size() == 2);
  assert(summaryMessage["collections"][0]["key"] == "PixelClusters");
  assert(summaryMessage["collections"][0]["enabled"] == true);
  assert(summaryMessage["collections"][0]["loaded"] == true);
  assert(summaryMessage["collections"][0]["totalHits"] == 5836);
  assert(summaryMessage["collections"][0]["visibleHits"] == 3790);
  assert(summaryMessage["collections"][1]["totalHits"] == 0);
  assert(summaryMessage["collections"][1]["visibleHits"] == 0);
  const nlohmann::json eventMessage =
      VP1SerializationJSON::serializePRDEvent(event, collections);
  assert(eventMessage["type"] == "eventData");
  assert(eventMessage["runNumber"] == "450000");
  assert(eventMessage["eventNumber"] == "1234567890123456789");
  assert(eventMessage["timestamp"] == "2026-10-15T12:34:56.123456789Z");
  assert(eventMessage["Hits"] == expected["Hits"]);

  const VP1SerializationJSON::PRDIdentity request{
      event, "PixelClusters", "0x75bcd15"};
  const nlohmann::json details = VP1SerializationJSON::serializePRDDetails(
      event, collections, request);
  assert(details["type"] == "objectDetails");
  assert(details["runNumber"] == "450000");
  assert(details["eventNumber"] == "1234567890123456789");
  assert(details["collection"] == "PixelClusters");
  assert(details["id"] == "0x75bcd15");
  assert(details["details"]["objectType"] == "PixelCluster");

  auto stale = request;
  stale.event.eventNumber = "1234567890123456790";
  assert(VP1SerializationJSON::serializePRDDetails(event, collections, stale)
             ["code"] == "staleEvent");

  auto missingCollection = request;
  missingCollection.collection = "MissingClusters";
  assert(VP1SerializationJSON::serializePRDDetails(
             event, collections, missingCollection)["code"] ==
         "collectionNotFound");

  auto missingHit = request;
  missingHit.id = "0xffffffffffffffff";
  assert(VP1SerializationJSON::serializePRDDetails(
             event, collections, missingHit)["code"] == "hitNotFound");
  return 0;
}
