/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#include "TgcStripLutCondAlg.h"

#include <fstream>
#include <memory>
#include <sstream>

#include "AthenaKernel/IOVInfiniteRange.h"
#include "StoreGate/WriteCondHandle.h"
#include "nlohmann/json.hpp"

namespace L1Muon::L1TGC {

StatusCode TgcStripLutCondAlg::initialize() {
  ATH_CHECK(m_readKey.initialize(!m_readKey.empty()));
  ATH_CHECK(m_writeKey.initialize());
  return StatusCode::SUCCESS;
}

StatusCode TgcStripLutCondAlg::execute(const EventContext& ctx) const {
  SG::WriteCondHandle writeHandle{m_writeKey, ctx};
  if (writeHandle.isValid()) {
    return StatusCode::SUCCESS;
  }
  writeHandle.addDependency(EventIDRange(IOVInfiniteRange::infiniteRunLB()));

  auto stripLut = std::make_unique<TgcStripLut>();
  if (!m_readKey.empty()) {
    // Reading from the conditions database (CREST) is not implemented yet.
    // To be added once the folder is available: the dependency of
    // writeHandle on the range of m_readKey, and a loop over the channels
    // passing the "data" attribute of each to addPayload().
  } else if (!m_jsonFile.value().empty()) {
    std::ifstream input{m_jsonFile.value()};
    if (!input.good()) {
      ATH_MSG_ERROR("Cannot open " << m_jsonFile.value());
      return StatusCode::FAILURE;
    }
    std::ostringstream content;
    content << input.rdbuf();
    ATH_CHECK(addPayload(content.str(), m_jsonFile.value(), *stripLut));
  } else {
    ATH_MSG_ERROR("Neither ReadKey nor JSONFile is set");
    return StatusCode::FAILURE;
  }

  ATH_MSG_INFO("Loaded " << stripLut->entryCount() << " Strip LUT entries"
                         << ", DataType " << stripLut->dataType()
                         << (stripLut->sideFolded() ? ", side-folded" : ""));
  ATH_CHECK(writeHandle.record(std::move(stripLut)));
  return StatusCode::SUCCESS;
}

StatusCode TgcStripLutCondAlg::addPayload(const std::string& payload,
                                          const std::string& source,
                                          TgcStripLut& table) const {
  const nlohmann::json parsed = nlohmann::json::parse(payload, nullptr, false);
  if (parsed.is_discarded()) {
    ATH_MSG_ERROR("The payload of " << source << " is not valid JSON");
    return StatusCode::FAILURE;
  }
  if (table.addPayload(parsed).isFailure()) {
    ATH_MSG_ERROR("Bad Strip LUT in " << source);
    return StatusCode::FAILURE;
  }
  return StatusCode::SUCCESS;
}

}  // namespace L1Muon::L1TGC
