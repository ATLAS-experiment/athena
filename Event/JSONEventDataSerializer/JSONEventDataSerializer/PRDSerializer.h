/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef JSONEVENTDATASERIALIZER_PRDSERIALIZER_H
#define JSONEVENTDATASERIALIZER_PRDSERIALIZER_H

#include <nlohmann/json.hpp>

#include <string>
#include <vector>

class Identifier;

namespace Trk {
class PrepRawData;
}

namespace JSON {

/// Lossless, JavaScript-safe representation of an Athena Identifier.
std::string serializeIdentifier(const Identifier& identifier);

/// Convert one Athena PRD to the common JSON Hits representation.
nlohmann::json serializePRD(const Trk::PrepRawData& prd);

/// Convert an ordered list of Athena PRDs to a JSON Hits array.
nlohmann::json
serializePRDs(const std::vector<const Trk::PrepRawData*>& prds);

/// Convert one Athena PRD to structured, on-demand object details.
nlohmann::json serializePRDDetails(const Trk::PrepRawData& prd);

} // namespace JSON

#endif
