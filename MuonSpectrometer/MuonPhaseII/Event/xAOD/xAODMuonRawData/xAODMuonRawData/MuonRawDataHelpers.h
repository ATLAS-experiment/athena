/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_MUONRAWDATAHELPERS_H
#define XAODMUONRAWDATA_MUONRAWDATAHELPERS_H

#include <algorithm>
#include <cstdint>

#include "xAODMuonRawData/MuonRobHeaderContainer.h"

/**
 * Helpers for the Phase-II muon RDO containers.
 *
 * Container contracts (to be guaranteed by every producer: digit -> RDO, RAW -> RDO):
 *  - the RDO containers are sorted by MuonRDO::identifierHash() (sortByIdentifierHash()), so that the
 *    hits of one detector element are contiguous. Per-chamber access with xAOD::ChamberViewer
 *    (xAODMuonViews): next() for sequential loops over the chambers, loadView(IdentifierHash) for
 *    random access to one chamber (binary search, O(log N))
 *  - the ROB header containers are sorted by MuonRobHeader::sourceId() (sortBySourceId()), for
 *    findRobHeader()
 * The helpers relying on the order do not check it (that would cost a full pass): use
 * isSortedByIdentifierHash() / isSortedBySourceId() in tests or debug checks.
 */
namespace xAOD {

  /// @brief Sort an RDO container (e.g. xAOD::MmRDOContainer) by identifierHash(). The aux store
  /// follows (DataVector::sort permutes it). The order of the hits of one element is not specified.
  template <typename RDOContainer>
  void sortByIdentifierHash(RDOContainer& rdos) {
    rdos.sort([](const auto* a, const auto* b) { return a->identifierHash() < b->identifierHash(); });
  }

  /// @brief Whether an RDO container is sorted by identifierHash()
  template <typename RDOContainer>
  bool isSortedByIdentifierHash(const RDOContainer& rdos) {
    return std::is_sorted(rdos.begin(), rdos.end(),
                          [](const auto& a, const auto& b) { return a->identifierHash() < b->identifierHash(); });
  }

  /// @brief Sort a ROB header container by sourceId()
  void sortBySourceId(MuonRobHeaderContainer& headers);

  /// @brief Whether a ROB header container is sorted by sourceId()
  bool isSortedBySourceId(const MuonRobHeaderContainer& headers);

  /// @brief The header of the ROB sourceId, from a container sorted by sourceId(); nullptr if absent.
  /// Binary search: O(log N).
  const MuonRobHeader* findRobHeader(const MuonRobHeaderContainer& headers, std::uint32_t sourceId);

}  // namespace xAOD

#endif  // XAODMUONRAWDATA_MUONRAWDATAHELPERS_H
