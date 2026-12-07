/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#include "xAODMuonRawData/MuonRawDataHelpers.h"

namespace xAOD {

  void sortBySourceId(MuonRobHeaderContainer& headers) {
    headers.sort([](const MuonRobHeader* a, const MuonRobHeader* b) { return a->sourceId() < b->sourceId(); });
  }

  bool isSortedBySourceId(const MuonRobHeaderContainer& headers) {
    return std::is_sorted(headers.begin(), headers.end(),
                          [](const MuonRobHeader* a, const MuonRobHeader* b) { return a->sourceId() < b->sourceId(); });
  }

  const MuonRobHeader* findRobHeader(const MuonRobHeaderContainer& headers, const std::uint32_t sourceId) {
    const auto it = std::lower_bound(headers.begin(), headers.end(), sourceId,
                                     [](const MuonRobHeader* h, const std::uint32_t id) { return h->sourceId() < id; });
    return (it != headers.end() && (*it)->sourceId() == sourceId) ? *it : nullptr;
  }

}  // namespace xAOD
