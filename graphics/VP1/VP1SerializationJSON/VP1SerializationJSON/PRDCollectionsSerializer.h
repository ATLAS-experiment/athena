/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef VP1SERIALIZATIONJSON_PRDCOLLECTIONSSERIALIZER_H
#define VP1SERIALIZATIONJSON_PRDCOLLECTIONSSERIALIZER_H

#include <nlohmann/json.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace Trk {
class PrepRawData;
}

namespace VP1SerializationJSON {

struct PRDCollection {
  std::string key;
  std::vector<const Trk::PrepRawData*> prds;
};

struct PRDCollectionSummary {
  std::string key;
  bool enabled = false;
  bool loaded = false;
  std::size_t totalHits = 0;
  std::size_t visibleHits = 0;
};

struct EventIdentity {
  std::string runNumber;
  std::string eventNumber;
  std::string timestamp;
  std::string timestampSeconds;
  std::string timestampNanoseconds;
};

struct PRDIdentity {
  EventIdentity event;
  std::string collection;
  std::string id;
};

/// Serialize an already captured set of visible VP1 PRD collections.
nlohmann::json serializePRDCollections(
    const std::vector<PRDCollection>& collections);

/// Serialize the identity of the event currently loaded by VP1.
nlohmann::json serializeEventMetadata(const EventIdentity& event);

/// Serialize the available PRD collections and their loaded/visible counts.
nlohmann::json serializeAvailablePRDCollections(
    const EventIdentity& event,
    const std::vector<PRDCollectionSummary>& collections);

/// Serialize the visible PRDs as a message suitable for network transport.
nlohmann::json serializePRDEvent(
    const EventIdentity& event,
    const std::vector<PRDCollection>& collections);

/// Resolve a PRD identity in the current VP1 snapshot and serialize its details.
/// Invalid/stale requests are returned as structured error messages.
nlohmann::json serializePRDDetails(
    const EventIdentity& currentEvent,
    const std::vector<PRDCollection>& collections,
    const PRDIdentity& requested);

} // namespace VP1SerializationJSON

#endif
