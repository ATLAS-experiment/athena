/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#undef NDEBUG
#include <cassert>
#include <iostream>
#include <map>
#include <memory>
#include <utility>
#include <vector>

#include "xAODMuonRawData/MmRDOAuxContainer.h"
#include "xAODMuonRawData/MmRDOContainer.h"
#include "xAODMuonRawData/MuonRawDataHelpers.h"
#include "xAODMuonRawData/MuonRobHeaderAuxContainer.h"
#include "xAODMuonRawData/MuonRobHeaderContainer.h"
#include "xAODMuonRawData/sTgcRDOAuxContainer.h"
#include "xAODMuonRawData/sTgcRDOContainer.h"
#include "xAODMuonViews/ChamberViewer.h"

namespace {

  /// unsorted detector element hashes of the test hits
  const std::vector<unsigned> s_hashes{5, 2, 9, 2, 5, 5, 7, 0};

  /// channel = 100 * hash + order of insertion: checks that the aux data follow the sorting
  template <typename Container>
  void fill(Container& rdos) {
    unsigned k{0};
    for (const unsigned hash : s_hashes) {
      auto* rdo = rdos.push_back(std::make_unique<typename Container::base_value_type>());
      rdo->setIdentifierHash(IdentifierHash{hash});
      rdo->setStatus(0);
      rdo->setChannel(static_cast<std::uint16_t>(100 * hash + k++));
    }
  }

  /// number of hits per hash of the test hits
  std::map<unsigned, std::size_t> expectedHits() {
    std::map<unsigned, std::size_t> expected;
    for (const unsigned hash : s_hashes) ++expected[hash];
    return expected;
  }

  /// per-chamber access to the sorted RDOs with the xAOD::ChamberViewer of xAODMuonViews
  template <typename Container>
  void testChamberViewer(const Container& rdos) {
    const std::map<unsigned, std::size_t> expected = expectedHits();

    // sequential loop over the chambers: one view per hash, in increasing order
    xAOD::ChamberViewer viewer{rdos};
    auto expItr = expected.begin();
    std::size_t nHits{0};
    do {
      assert(expItr != expected.end());
      assert(viewer.size() == expItr->second);
      for (const auto* rdo : viewer) assert(rdo->identifierHash() == expItr->first);
      nHits += viewer.size();
      ++expItr;
    } while (viewer.next());
    assert(expItr == expected.end() && nHits == rdos.size());

    // random access (binary search): present, missing, below and above the stored hashes
    xAOD::ChamberViewer chamber{rdos};
    for (unsigned hash = 12; hash-- > 0;) {
      const auto itr = expected.find(hash);
      const std::size_t n = itr != expected.end() ? itr->second : 0;
      assert(chamber.loadView(IdentifierHash{hash}) == (n > 0));
      assert(chamber.size() == n);
      for (const auto* rdo : chamber) assert(rdo->identifierHash() == hash);
    }
  }

  template <typename Container>
  void testSortAndView(Container& rdos) {
    fill(rdos);
    assert(!xAOD::isSortedByIdentifierHash(rdos));
    xAOD::sortByIdentifierHash(rdos);
    assert(xAOD::isSortedByIdentifierHash(rdos));
    assert(rdos.size() == s_hashes.size());
    // const view: range-for over a non-const DataVector gives ElementProxy, not pointers
    for (const auto* rdo : std::as_const(rdos)) assert(static_cast<unsigned>(rdo->channel() / 100) == rdo->identifierHash());  // aux data followed

    testChamberViewer(rdos);
  }

  void testRobHeaders() {
    xAOD::MuonRobHeaderContainer headers;
    xAOD::MuonRobHeaderAuxContainer headersAux;
    headers.setStore(&headersAux);
    for (const std::uint32_t id : {0x6B0002U, 0x6B0000U, 0x6C0003U, 0x6B0001U}) {
      xAOD::MuonRobHeader* h = headers.push_back(std::make_unique<xAOD::MuonRobHeader>());
      h->setSourceId(id);
      h->setTechnology(Muon::MuonStationIndex::TechnologyIndex::MM);
      h->setFlags(0);
    }
    assert(!xAOD::isSortedBySourceId(headers));
    xAOD::sortBySourceId(headers);
    assert(xAOD::isSortedBySourceId(headers));
    for (const std::uint32_t id : {0x6B0000U, 0x6B0001U, 0x6B0002U, 0x6C0003U}) {
      const xAOD::MuonRobHeader* h = xAOD::findRobHeader(headers, id);
      assert(h && h->sourceId() == id);
    }
    assert(!xAOD::findRobHeader(headers, 0x6B0003U));
    assert(!xAOD::findRobHeader(headers, 0x0U));
    assert(!xAOD::findRobHeader(headers, 0xFFFFFFFFU));

    // flag a ROB through the non-const container (sorted: 0x6B0001 is the second one), no const_cast
    assert(headers[1]->sourceId() == 0x6B0001U);
    assert(xAOD::findRobHeader(headers, 0x6B0001U)->isValid());
    headers[1]->setFlag(xAOD::MuonRobHeader::Flag::Truncated);
    assert(!xAOD::findRobHeader(headers, 0x6B0001U)->isValid());

    // empty containers
    const xAOD::MuonRobHeaderContainer noHeaders;
    assert(!xAOD::findRobHeader(noHeaders, 0x6B0001U));
    const xAOD::MmRDOContainer noRdos;
    xAOD::ChamberViewer noView{noRdos};
    assert(!noView.loadView(IdentifierHash{1}) && noView.size() == 0);
  }

}  // namespace

int main() {
  xAOD::MmRDOContainer mm;
  xAOD::MmRDOAuxContainer mmAux;
  mm.setStore(&mmAux);
  testSortAndView(mm);

  xAOD::sTgcRDOContainer stgc;
  xAOD::sTgcRDOAuxContainer stgcAux;
  stgc.setStore(&stgcAux);
  testSortAndView(stgc);

  testRobHeaders();

  std::cout << "ut_xAODMuonRawDataHelpers: OK" << std::endl;
  return 0;
}
