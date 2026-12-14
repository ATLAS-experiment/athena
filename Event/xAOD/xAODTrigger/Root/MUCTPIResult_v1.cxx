/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// System include(s):
#include <algorithm>
#include <format>
#include <numeric>
#include <stdexcept>

// xAOD include(s):
#include "xAODCore/AuxStoreAccessorMacros.h"

// Local include(s):
#include "xAODTrigger/versions/MUCTPIResult_v1.h"

namespace xAOD {

  //================================= INITIALISATION =================================

  // Store the header and TTC information as given
  void MUCTPIResult_v1::setHeader(uint8_t offset, uint8_t window, uint16_t triggerType, uint16_t triggerBCID,
                                  uint32_t orbitID, uint32_t runNumber, uint64_t L1ID) {
    setOffset(offset);
    setWindow(window);
    setTriggerType(triggerType);
    setTriggerBCID(triggerBCID);
    setOrbitID(orbitID);
    setRunNumber(runNumber);
    setL1ID(L1ID);
  }

  // Store the per-slice and per-candidate information as given
  void MUCTPIResult_v1::initialize(const std::vector<SliceInfo>& slices, const std::vector<CandidateInfo>& candidates) {

    // Unpack the per-slice information into the flat per-slice and per-slice-and-MSP vectors
    std::vector<uint16_t> bcids;
    std::vector<char> multFlags;
    std::vector<uint8_t> candidateCounts;
    std::vector<uint32_t> multBits;
    for (const SliceInfo& slice : slices) {
      bcids.push_back(slice.bcid);
      multFlags.push_back(slice.multiplicityFlag ? 1 : 0);
      candidateCounts.push_back(slice.numberOfCandidates);
      for (size_t msp = 0; msp < NUMBER_OF_MSPS; ++msp) {
        multBits.insert(multBits.end(), slice.multiplicityBits[msp].begin(), slice.multiplicityBits[msp].end());
      }
    }
    setTimesliceBCIDs(bcids);
    setTimesliceMultiplicityFlags(multFlags);
    setTimesliceCandidateCounts(candidateCounts);
    setMultiplicityBits(multBits);

    // Unpack the per-candidate information into the flat per-candidate vectors
    std::vector<ElementLink<xAOD::MuonRoIContainer>> muonRoILinks;
    std::vector<uint8_t> mspNumbers, fibreNumbers, boardIDs;
    std::vector<char> globalFlags, vetoFlags, errorFlags;
    for (const CandidateInfo& cand : candidates) {
      muonRoILinks.push_back(cand.muonRoILink);
      mspNumbers.push_back(cand.mspNumber);
      fibreNumbers.push_back(cand.fibreNumber);
      boardIDs.push_back(cand.boardID);
      globalFlags.push_back(cand.globalFlag ? 1 : 0);
      vetoFlags.push_back(cand.vetoFlag ? 1 : 0);
      errorFlags.push_back(cand.errorFlag ? 1 : 0);
    }
    setCandidateMuonRoILinks(muonRoILinks);
    setCandidateMSPNumbers(mspNumbers);
    setCandidateFibreNumbers(fibreNumbers);
    setCandidateBoardIDs(boardIDs);
    setCandidateGlobalFlags(globalFlags);
    setCandidateVetoFlags(vetoFlags);
    setCandidateErrorFlags(errorFlags);
  }

  //================================= HEADER AND TTC INFORMATION =================================

  // Get/set the readout window offset
  AUXSTORE_PRIMITIVE_SETTER_AND_GETTER(MUCTPIResult_v1, uint8_t, offset, setOffset)

  // Get/set the readout window size
  AUXSTORE_PRIMITIVE_SETTER_AND_GETTER(MUCTPIResult_v1, uint8_t, window, setWindow)

  // Get/set the trigger type
  AUXSTORE_PRIMITIVE_SETTER_AND_GETTER(MUCTPIResult_v1, uint16_t, triggerType, setTriggerType)

  // Get/set the trigger BCID
  AUXSTORE_PRIMITIVE_SETTER_AND_GETTER(MUCTPIResult_v1, uint16_t, triggerBCID, setTriggerBCID)

  // Get/set the orbit ID
  AUXSTORE_PRIMITIVE_SETTER_AND_GETTER(MUCTPIResult_v1, uint32_t, orbitID, setOrbitID)

  // Get/set the run number
  AUXSTORE_PRIMITIVE_SETTER_AND_GETTER(MUCTPIResult_v1, uint32_t, runNumber, setRunNumber)

  // Get/set the L1ID
  AUXSTORE_PRIMITIVE_SETTER_AND_GETTER(MUCTPIResult_v1, uint64_t, L1ID, setL1ID)

  //================================= TIMESLICE INFORMATION =================================

  // Get/set the BCID of every timeslice
  AUXSTORE_OBJECT_SETTER_AND_GETTER(MUCTPIResult_v1, std::vector<uint16_t>, timesliceBCIDs, setTimesliceBCIDs)

  // Get/set the multiplicity flag of every timeslice
  AUXSTORE_OBJECT_SETTER_AND_GETTER(MUCTPIResult_v1, std::vector<char>, timesliceMultiplicityFlags, setTimesliceMultiplicityFlags)

  // Get/set the number of candidates of every timeslice
  AUXSTORE_OBJECT_SETTER_AND_GETTER(MUCTPIResult_v1, std::vector<uint8_t>, timesliceCandidateCounts, setTimesliceCandidateCounts)

  // Get the timeslice BCID
  uint16_t MUCTPIResult_v1::timesliceBCID(unsigned int slice) const {
    return timesliceBCIDs().at(slice);
  }

  // Get the multiplicity flag
  bool MUCTPIResult_v1::multiplicityFlag(unsigned int slice) const {
    return timesliceMultiplicityFlags().at(slice) != 0;
  }

  // Get the number of candidates
  uint8_t MUCTPIResult_v1::numberOfCandidates(unsigned int slice) const {
    return timesliceCandidateCounts().at(slice);
  }

  // Get the total number of candidates in the readout window
  size_t MUCTPIResult_v1::totalNumberOfCandidates() const {
    const auto& counts = timesliceCandidateCounts();
    return std::accumulate(counts.begin(), counts.end(), size_t{0});
  }

  // Get the central slice of the readout window
  unsigned int MUCTPIResult_v1::centralSlice() const {
    return window() / 2;
  }

  //================================= MULTIPLICITY INFORMATION =================================

  // Get/set the multiplicity bits of every slice and MSP
  AUXSTORE_OBJECT_SETTER_AND_GETTER(MUCTPIResult_v1, std::vector<uint32_t>, multiplicityBits, setMultiplicityBits)

  // Check whether multiplicity data is available for a given slice and MSP
  // A slice with the multiplicity flag set has multiplicity data for every MSP
  bool MUCTPIResult_v1::hasMultiplicities(unsigned int slice, unsigned int msp) const {
    return slice < timesliceMultiplicityFlags().size() && msp < NUMBER_OF_MSPS && multiplicityFlag(slice);
  }

  // Get the multiplicity value starting at startBit (connector-relative) for a given MSP, in the central slice
  unsigned int MUCTPIResult_v1::getMultiplicity(const std::string& connName, size_t startBit, unsigned int nBits, unsigned int msp) const {
    return getMultiplicity(connName, startBit, nBits, msp, centralSlice());
  }

  // Get the multiplicity value starting at startBit (connector-relative) for a given MSP and slice
  unsigned int MUCTPIResult_v1::getMultiplicity(const std::string& connName, size_t startBit, unsigned int nBits, unsigned int msp, unsigned int slice) const {

    // The connector must be a MUCTPI connector
    if (connName.rfind(connectorPrefix(), 0) != 0) {
      throw std::invalid_argument(std::format("MUCTPIResult_v1::getMultiplicity: connector {} is not a {} connector",
                                              connName, connectorPrefix()));
    }

    // The width comes from the L1 menu and must be the fixed width of every multiplicity
    if (nBits != BITS_PER_MULTIPLICITY) {
      throw std::invalid_argument(std::format("MUCTPIResult_v1::getMultiplicity: width of {} bits requested, expected {}",
                                              nBits, BITS_PER_MULTIPLICITY));
    }
    if (startBit + nBits > NUMBER_OF_MULTIPLICITY_BITS) {
      throw std::out_of_range(std::format("MUCTPIResult_v1::getMultiplicity: bits {}-{} requested, but there are only {} multiplicity bits",
                                          startBit, startBit + nBits - 1, NUMBER_OF_MULTIPLICITY_BITS));
    }

    // No multiplicity data for this slice/MSP
    if (!hasMultiplicities(slice, msp)) return 0;

    unsigned int value = 0;
    for (size_t i = 0; i < nBits; ++i) {
      value |= (getBit(startBit + i, slice, msp) ? 1u : 0u) << i;
    }
    return value;
  }

  // Find where one of the multiplicity bits is stored in the 32-bit words of an MSP: bit i is at position i%32 of word i/32
  std::pair<size_t, unsigned int> MUCTPIResult_v1::multiplicityBitPosition(size_t i) {
    if (i >= NUMBER_OF_MULTIPLICITY_BITS) {
      throw std::out_of_range(std::format("MUCTPIResult_v1::multiplicityBitPosition: bit {} requested, but there are only {} multiplicity bits",
                                          i, NUMBER_OF_MULTIPLICITY_BITS));
    }
    return {i / BITS_PER_WORD, static_cast<unsigned int>(i % BITS_PER_WORD)};
  }

  // Get the connector name prefix for the MUCTPI input to the CTP
  std::string MUCTPIResult_v1::connectorPrefix() const {
    return "MuCTPI";
  }

  //================================= PER-CANDIDATE INFORMATION =================================

  // Get/set the link to the xAOD::MuonRoI of every candidate
  AUXSTORE_OBJECT_SETTER_AND_GETTER(MUCTPIResult_v1, std::vector<ElementLink<xAOD::MuonRoIContainer>>, candidateMuonRoILinks, setCandidateMuonRoILinks)

  // Get/set the MSP number of every candidate
  AUXSTORE_OBJECT_SETTER_AND_GETTER(MUCTPIResult_v1, std::vector<uint8_t>, candidateMSPNumbers, setCandidateMSPNumbers)

  // Get/set the MUCTPI to Global readout fibre number of every candidate
  AUXSTORE_OBJECT_SETTER_AND_GETTER(MUCTPIResult_v1, std::vector<uint8_t>, candidateFibreNumbers, setCandidateFibreNumbers)

  // Get/set the sector logic board ID of every candidate
  AUXSTORE_OBJECT_SETTER_AND_GETTER(MUCTPIResult_v1, std::vector<uint8_t>, candidateBoardIDs, setCandidateBoardIDs)

  // Get/set the global flag of every candidate
  AUXSTORE_OBJECT_SETTER_AND_GETTER(MUCTPIResult_v1, std::vector<char>, candidateGlobalFlags, setCandidateGlobalFlags)

  // Get/set the veto flag of every candidate
  AUXSTORE_OBJECT_SETTER_AND_GETTER(MUCTPIResult_v1, std::vector<char>, candidateVetoFlags, setCandidateVetoFlags)

  // Get/set the error flag of every candidate
  AUXSTORE_OBJECT_SETTER_AND_GETTER(MUCTPIResult_v1, std::vector<char>, candidateErrorFlags, setCandidateErrorFlags)

  // Get the link to the xAOD::MuonRoI of a candidate
  const ElementLink<xAOD::MuonRoIContainer>& MUCTPIResult_v1::candidateMuonRoILink(unsigned int slice, unsigned int cand) const {
    return candidateMuonRoILinks().at(candidateIndex(slice, cand));
  }

  // Get the MuonRoIContainer of a slice from its first candidate's link, or nullptr if the slice has no candidates
  const xAOD::MuonRoIContainer* MUCTPIResult_v1::sliceContainer(unsigned int slice) const {
    if (numberOfCandidates(slice) == 0) return nullptr;
    return candidateMuonRoILink(slice, 0).getStorableObjectPointer();
  }

  // Get the xAOD::MuonRoI of a candidate, or nullptr if its link cannot be resolved (e.g. container not available)
  const xAOD::MuonRoI* MUCTPIResult_v1::candidate(unsigned int slice, unsigned int cand) const {
    const ElementLink<xAOD::MuonRoIContainer>& link = candidateMuonRoILink(slice, cand);
    return link.isValid() ? *link : nullptr;
  }

  // Get the MSP number of a candidate
  uint8_t MUCTPIResult_v1::candidateMSPNumber(unsigned int slice, unsigned int cand) const {
    return candidateMSPNumbers().at(candidateIndex(slice, cand));
  }

  // Get the MUCTPI to Global readout fibre number of a candidate
  uint8_t MUCTPIResult_v1::candidateFibreNumber(unsigned int slice, unsigned int cand) const {
    return candidateFibreNumbers().at(candidateIndex(slice, cand));
  }

  // Get the sector logic board ID of a candidate
  uint8_t MUCTPIResult_v1::candidateBoardID(unsigned int slice, unsigned int cand) const {
    return candidateBoardIDs().at(candidateIndex(slice, cand));
  }

  // Get the global flag of a candidate
  bool MUCTPIResult_v1::candidateGlobalFlag(unsigned int slice, unsigned int cand) const {
    return candidateGlobalFlags().at(candidateIndex(slice, cand)) != 0;
  }

  // Get the veto flag of a candidate
  bool MUCTPIResult_v1::candidateVetoFlag(unsigned int slice, unsigned int cand) const {
    return candidateVetoFlags().at(candidateIndex(slice, cand)) != 0;
  }

  // Get the error flag of a candidate
  bool MUCTPIResult_v1::candidateErrorFlag(unsigned int slice, unsigned int cand) const {
    return candidateErrorFlags().at(candidateIndex(slice, cand)) != 0;
  }

  // Get the candidate pT from its xAOD::MuonRoI
  float MUCTPIResult_v1::candidatePt(unsigned int slice, unsigned int cand) const {
    const xAOD::MuonRoI* roi = candidate(slice, cand);
    if (!roi) {
      throw std::runtime_error(std::format("MUCTPIResult_v1::candidatePt: no valid MuonRoI link for candidate {} of slice {}",
                                           cand, slice));
    }
    return roi->pt();
  }

  //================================= ISSUE CHECKING =================================

  // Check the object for issues: contents inconsistent with each other or with the readout data format
  std::vector<std::string> MUCTPIResult_v1::checkForIssues() const {
    std::vector<std::string> issues;
    checkReadoutWindow(issues);

    // The per-slice contents can only be checked if the per-slice vectors have the expected sizes
    if (checkSliceSizes(issues)) {
      checkMultiplicities(issues);
    }

    checkCandidates(issues);
    return issues;
  }

  //================================= PRINT OBJECT INFORMATION =================================

  // Save the information of the object to a string
  // Any issues are printed first, then as much of the contents as can be accessed
  std::string MUCTPIResult_v1::dump() const {

    std::string s = "\n*BEGIN* xAOD::MUCTPIResult_v1\n";

    const std::vector<std::string> issues = checkForIssues();
    if (!issues.empty()) {
      s += " Issues:\n";
      for (const std::string& issue : issues) {
        s += std::format("   {}\n", issue);
      }
    }

    s += printHeaderAndTTCInfo();

    // Loop over all BCs in the readout window and print information about the timeslice, muon threshold multiplicities, and muon candidates
    // A slice that cannot be accessed because of an issue is reported and skipped
    s += std::format(" Timeslices ({}):\n", window());
    for (unsigned int i = 0; i < window(); ++i) {
      try {
        std::string slice = printTimesliceHeader(i);
        slice += printMultiplicities(i);
        slice += printCandidates(i);
        s += slice;
      }
      catch (const std::exception& e) {
        s += std::format("  [{}] (cannot be printed: {})\n", i, e.what());
      }
    }

    s += "*END* xAOD::MUCTPIResult_v1\n";
    return s;
  }

  //================================= PRIVATE HELPER FUNCTIONS =================================

  // Get the index of a slice and MSP in the vectors with one entry per slice and MSP, by slice and then by MSP
  size_t MUCTPIResult_v1::mspIndex(unsigned int slice, unsigned int msp) {
    return static_cast<size_t>(slice) * NUMBER_OF_MSPS + msp;
  }

  // Get the index of a candidate in the flat per-candidate vectors
  // This is the number of candidates in the earlier slices plus the index of the candidate within this slice
  size_t MUCTPIResult_v1::candidateIndex(unsigned int slice, unsigned int cand) const {
    const auto& counts = timesliceCandidateCounts();
    if (slice >= counts.size()) {
      throw std::out_of_range(std::format("MUCTPIResult_v1::candidateIndex: slice {} is outside the readout window of {} slices",
                                          slice, counts.size()));
    }
    if (cand >= counts[slice]) {
      throw std::out_of_range(std::format("MUCTPIResult_v1::candidateIndex: candidate {} requested, but slice {} has {} candidates",
                                          cand, slice, counts[slice]));
    }
    return std::accumulate(counts.begin(), counts.begin() + slice, size_t{cand});
  }

  // Get the index of the first word of a slice and MSP in the multiplicity bits
  // Every slice has the words of every MSP, by slice and then by MSP
  size_t MUCTPIResult_v1::multiplicityWordIndex(unsigned int slice, unsigned int msp) const {
    if (slice >= window() || msp >= NUMBER_OF_MSPS) {
      throw std::out_of_range(std::format("MUCTPIResult_v1::multiplicityWordIndex: slice {} and MSP {} requested, but there are {} slices and {} MSPs",
                                          slice, msp, window(), NUMBER_OF_MSPS));
    }
    return mspIndex(slice, msp) * WORDS_PER_MSP;
  }

  // Get a specific bit from the multiplicity bits of a given slice and MSP
  bool MUCTPIResult_v1::getBit(size_t i, unsigned int slice, unsigned int msp) const {

    // Throws if the bit index is out of range
    const std::pair<size_t, unsigned int> position = multiplicityBitPosition(i);

    if (!hasMultiplicities(slice, msp)) return false;

    const uint32_t word = multiplicityBits().at(multiplicityWordIndex(slice, msp) + position.first);
    return (word >> position.second) & 0x1u;
  }

  // Print the header/TTC information block
  std::string MUCTPIResult_v1::printHeaderAndTTCInfo() const {
    std::string s = " Header and TTC information:\n";
    s += std::format("   Readout window offset  : {}\n", offset());
    s += std::format("   Readout window size    : {}\n", window());
    s += std::format("   Trigger type           : {}\n", triggerType());
    s += std::format("   Trigger BCID           : {}\n", triggerBCID());
    s += std::format("   Orbit ID               : {}\n", orbitID());
    s += std::format("   Run number             : {}\n", runNumber());
    s += std::format("   L1ID                   : {}\n", L1ID());
    return s;
  }

  // Print the one-line summary for a given timeslice
  std::string MUCTPIResult_v1::printTimesliceHeader(unsigned int slice) const {
    return std::format("  [{}] BCID = {} multiplicity flag = {:d} number of candidates = {}\n",
                       slice, timesliceBCID(slice), multiplicityFlag(slice), numberOfCandidates(slice));
  }

  // Print the multiplicities for a given slice, for each MSP with data
  // Returns an empty string if the slice has no multiplicity data for any MSP
  std::string MUCTPIResult_v1::printMultiplicities(unsigned int slice) const {
    std::string s;

    // Go through each MSP separately, skipping any MSP with no multiplicity data for this slice
    for (unsigned int msp = 0; msp < NUMBER_OF_MSPS; ++msp) {

      if (!hasMultiplicities(slice, msp)) continue;

      s += std::format("     Multiplicities (Side {} MSP {}):\n", msp < 2 ? "A" : "C", msp % 2);

      // Get each multiplicity value from the multiplicity bits, in bit order
      s += "      ";
      for (unsigned int m = 0; m < NUMBER_OF_MULTIPLICITIES; ++m) {
        s += std::format(" {}", getMultiplicity(connectorPrefix(), m * BITS_PER_MULTIPLICITY, BITS_PER_MULTIPLICITY, msp, slice));
      }
      s += "\n";
    }

    return s;
  }

  // Print the candidate list for a given slice, with the per-candidate information and the properties of the linked xAOD::MuonRoI
  std::string MUCTPIResult_v1::printCandidates(unsigned int slice) const {
    std::string s = "     Candidates:\n";

    if (slice >= timesliceCandidateCounts().size()) {
      s += "       (no such slice)\n";
      return s;
    }

    const unsigned int nCand = numberOfCandidates(slice);
    if (nCand == 0) {
      s += "       (No candidates)\n";
      return s;
    }

    // Loop over the candidates of this slice
    for (unsigned int c = 0; c < nCand; ++c) {
      s += std::format("       [{}]", c);
      const xAOD::MuonRoI* roi = candidate(slice, c);
      if (roi) {
        s += std::format(" pT = {:g} eta = {:g} phi = {:g}", candidatePt(slice, c), roi->eta(), roi->phi());
      } else {
        s += " (no valid MuonRoI link)";
      }
      s += std::format(" MSP = {} fibre = {} board ID = {} global flag = {:d} veto flag = {:d} error flag = {:d}\n",
                       candidateMSPNumber(slice, c), candidateFibreNumber(slice, c), candidateBoardID(slice, c),
                       candidateGlobalFlag(slice, c), candidateVetoFlag(slice, c), candidateErrorFlag(slice, c));
    }

    return s;
  }

  // Check that the size of a vector is as expected
  bool MUCTPIResult_v1::checkSize(std::vector<std::string>& issues, std::string_view name, size_t size, size_t expected) {
    if (size == expected) return true;
    issues.push_back(std::format("{} has {} entries, expected {}", name, size, expected));
    return false;
  }

  // Check that the readout window offset and size are within the valid range
  // A window size of 0 means the object is blank
  void MUCTPIResult_v1::checkReadoutWindow(std::vector<std::string>& issues) const {
    if (offset() > LVL1::MUCTPIDataformat::READOUT_MAX_OFFSET) {
      issues.push_back(std::format("Readout window offset {} is outside the range 0-{}",
                                   offset(), LVL1::MUCTPIDataformat::READOUT_MAX_OFFSET));
    }
    if (window() < LVL1::MUCTPIDataformat::READOUT_MIN_WINDOW || window() > LVL1::MUCTPIDataformat::READOUT_MAX_WINDOW) {
      issues.push_back(std::format("Readout window size {} is outside the range {}-{}",
                                   window(), LVL1::MUCTPIDataformat::READOUT_MIN_WINDOW, LVL1::MUCTPIDataformat::READOUT_MAX_WINDOW));
    }
  }

  // Check that the per-slice vectors and the multiplicity bits vector have the expected sizes
  // Each per-slice vector has one entry per slice, and the multiplicity vectors one entry per slice and MSP (and word)
  bool MUCTPIResult_v1::checkSliceSizes(std::vector<std::string>& issues) const {
    const size_t nSlices = window();
    bool ok = checkSize(issues, "timesliceBCIDs", timesliceBCIDs().size(), nSlices);
    ok &= checkSize(issues, "timesliceMultiplicityFlags", timesliceMultiplicityFlags().size(), nSlices);
    ok &= checkSize(issues, "timesliceCandidateCounts", timesliceCandidateCounts().size(), nSlices);
    ok &= checkSize(issues, "multiplicityBits", multiplicityBits().size(), nSlices * NUMBER_OF_MSPS * WORDS_PER_MSP);
    return ok;
  }

  // Check that the multiplicity bits are consistent with the multiplicity flags and the number of multiplicity bits
  void MUCTPIResult_v1::checkMultiplicities(std::vector<std::string>& issues) const {
    constexpr unsigned int nUsedBitsInLastWord = NUMBER_OF_MULTIPLICITY_BITS % BITS_PER_WORD;
    constexpr uint32_t unusedBitsMask = (nUsedBitsInLastWord == 0) ? 0u : ~((1u << nUsedBitsInLastWord) - 1u);

    // A slice without multiplicity data has all its multiplicity bits at 0
    // The bits after the last multiplicity bit are unused and must be 0, which can only happen in the last word
    const auto& bits = multiplicityBits();
    for (unsigned int slice = 0; slice < window(); ++slice) {
      for (unsigned int msp = 0; msp < NUMBER_OF_MSPS; ++msp) {
        const size_t first = multiplicityWordIndex(slice, msp);
        if (!multiplicityFlag(slice)) {
          const bool anyBitSet = std::any_of(bits.begin() + first, bits.begin() + first + WORDS_PER_MSP, [](uint32_t w) { return w != 0; });
          if (anyBitSet) {
            issues.push_back(std::format("Slice {} MSP {} has multiplicity bits set, but the slice has no multiplicity data", slice, msp));
          }
        }
        else if (bits[first + WORDS_PER_MSP - 1] & unusedBitsMask) {
          issues.push_back(std::format("Slice {} MSP {} has bits set after the {} multiplicity bits",
                                       slice, msp, NUMBER_OF_MULTIPLICITY_BITS));
        }
      }
    }
  }

  // Check that the per-candidate vectors have the expected sizes, and that the MSP and fibre numbers are within range
  void MUCTPIResult_v1::checkCandidates(std::vector<std::string>& issues) const {

    // The number of candidates of each slice is within the readout limit
    const auto& counts = timesliceCandidateCounts();
    for (size_t slice = 0; slice < counts.size(); ++slice) {
      if (counts[slice] > LVL1::MUCTPIDataformat::READOUT_MAX_CANDIDATES) {
        issues.push_back(std::format("Slice {} has {} candidates, expected at most {}",
                                     slice, counts[slice], LVL1::MUCTPIDataformat::READOUT_MAX_CANDIDATES));
      }
    }

    // Each per-candidate vector has one entry per candidate
    const size_t nCand = totalNumberOfCandidates();
    checkSize(issues, "candidateMuonRoILinks", candidateMuonRoILinks().size(), nCand);
    checkSize(issues, "candidateMSPNumbers", candidateMSPNumbers().size(), nCand);
    checkSize(issues, "candidateFibreNumbers", candidateFibreNumbers().size(), nCand);
    checkSize(issues, "candidateBoardIDs", candidateBoardIDs().size(), nCand);
    checkSize(issues, "candidateGlobalFlags", candidateGlobalFlags().size(), nCand);
    checkSize(issues, "candidateVetoFlags", candidateVetoFlags().size(), nCand);
    checkSize(issues, "candidateErrorFlags", candidateErrorFlags().size(), nCand);

    // The MSP numbers are within range
    const auto& mspNumbers = candidateMSPNumbers();
    for (size_t i = 0; i < mspNumbers.size(); ++i) {
      if (mspNumbers[i] >= NUMBER_OF_MSPS) {
        issues.push_back(std::format("Candidate {} has MSP number {}, expected less than {}", i, mspNumbers[i], NUMBER_OF_MSPS));
      }
    }

    // The fibre numbers are within range
    const auto& fibreNumbers = candidateFibreNumbers();
    for (size_t i = 0; i < fibreNumbers.size(); ++i) {
      if (fibreNumbers[i] >= NUMBER_OF_FIBRES_PER_MSP) {
        issues.push_back(std::format("Candidate {} has readout fibre number {}, expected less than {}",
                                     i, fibreNumbers[i], NUMBER_OF_FIBRES_PER_MSP));
      }
    }
  }

}
