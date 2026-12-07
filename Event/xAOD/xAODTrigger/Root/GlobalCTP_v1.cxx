/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

// System include(s):
#include <stdexcept>

// xAOD include(s):
#include "xAODCore/AuxStoreAccessorMacros.h"

// Local include(s):
#include "xAODTrigger/versions/GlobalCTP_v1.h"

// Global Trigger input sizes, from the common CTP definitions
#include "L1CTCommon/CTP_Constants.h"

namespace xAOD {

  using namespace LVL1::CTPConstants;

  // ------------------------------ Initialise methods ----------------------------------------

  // Initialise the object given the 1024 bits from L1Global in the form of 16 64-bit input words.
  // Shorter input is padded with zero words; longer input is rejected.
  std::string GlobalCTP_v1::initialize(const std::vector<uint64_t>& data) {
    if (data.size() > GLOBAL_INPUT_NUM_WORDS) {
      return "GlobalCTP input has " + std::to_string(data.size()) +
             " words, expected at most " + std::to_string(GLOBAL_INPUT_NUM_WORDS);
    }
    std::vector<uint64_t> words(data);
    words.resize(GLOBAL_INPUT_NUM_WORDS, 0);
    setOptLinkData(words);
    return "";
  }

  // Initialise the object given the 1024 bits from L1Global in the form of a std::bitset
  void GlobalCTP_v1::initialize(const std::bitset<GLOBAL_INPUT_TOTAL_BITS>& data) {

    std::vector<uint64_t> words(GLOBAL_INPUT_NUM_WORDS);

    // Set words from bitset
    for (size_t i = 0; i < words.size(); ++i) {
        uint64_t value = 0;
        for (size_t b = 0; b < GLOBAL_INPUT_BITS_PER_WORD; ++b) {
            if (data.test(i * GLOBAL_INPUT_BITS_PER_WORD + b))
                value |= (uint64_t(1) << b);
        }
        words[i] = value;
    }

    setOptLinkData(words);
  }

  // ------------------------------ Getter/Setter methods -------------------------------------

  AUXSTORE_OBJECT_SETTER_AND_GETTER(GlobalCTP_v1, std::vector<uint64_t>, optLinkData, setOptLinkData);

  // ------------------------------ Helper methods --------------------------------------------

  // Get the optical link data in the form of a 1024 bitset
  std::bitset<GLOBAL_INPUT_TOTAL_BITS> GlobalCTP_v1::bitset() const {
    std::bitset<GLOBAL_INPUT_TOTAL_BITS> bits;
    const auto& arr = optLinkData();
    for (size_t i = 0; i < arr.size(); ++i)
      bits |= std::bitset<GLOBAL_INPUT_TOTAL_BITS>(arr[i]) << (i * GLOBAL_INPUT_BITS_PER_WORD);
    return bits;
  }


  // ------------------------------ CTP simulation interface methods ---------------------------

  // Get the connector name prefix for the Global Trigger optical inputs
  std::string GlobalCTP_v1::connectorPrefix() const {
    return "GlobalOpt";
  }

  // Get the bit value at a given connector-relative start bit within a named connector
  // Each connector carries 128 bits (2 x uint64_t words); startBit is 0..127 within that connector
  unsigned int GlobalCTP_v1::getMultiplicity(const std::string& connName, size_t startBit, size_t nbits) const {
    // Extract link index from "GlobalOptN"
    size_t linkIndex = std::stoul(connName.substr(connectorPrefix().size()));

    const auto& words = optLinkData();
    if (startBit + nbits > GLOBAL_INPUT_BITS_PER_LINK ||
        (linkIndex + 1) * GLOBAL_INPUT_WORDS_PER_LINK > words.size()) {
      throw std::out_of_range("GlobalCTP: bits " + std::to_string(startBit) + "-" +
                              std::to_string(startBit + nbits - 1) + " of " + connName +
                              " are outside the stored data (" + std::to_string(words.size()) + " words)");
    }

    unsigned int value = 0;
    for (size_t i = 0; i < nbits; ++i) {
      size_t bit = startBit + i;
      size_t wordIndex = linkIndex * GLOBAL_INPUT_WORDS_PER_LINK + (bit / GLOBAL_INPUT_BITS_PER_WORD);
      size_t bitInWord = bit % GLOBAL_INPUT_BITS_PER_WORD;
      value |= ((words[wordIndex] >> bitInWord) & 1ULL) << i;
    }
    return value;
  }

}
