/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef XAODTRIGGER_VERSIONS_GLOBALCTP_V1_H
#define XAODTRIGGER_VERSIONS_GLOBALCTP_V1_H

// System include(s):
#include <cstdint>
#include <vector>
#include <string>
#include <bitset>

// EDM include(s):
#include "AthContainers/AuxElement.h"

#include "L1CTCommon/CTP_Constants.h"

namespace xAOD {

  /**
  * @class GlobalCTP_v1
  * @brief This is the L1Global input data class for the CTP.
  */

  class GlobalCTP_v1 : public SG::AuxElement {

  public:

    // ---------------- Initialize method --------------------------------------

    /**
    * @brief Initialise the object given some input std::vector<uint64_t> data.
    * @param data Input data: at most 16 x 64-bit words (8 optical links x 128 bits).
    *        If fewer than 16 words are given, the missing words are set to 0.
    * @return Empty string on success; otherwise an error message, and nothing is stored.
    */
    std::string initialize(const std::vector<uint64_t>& data);

    /**
    * @brief Initialise the object given some input 1024-bit std::bitset data.
    * @param data Input data.
    */
    void initialize(const std::bitset<LVL1::CTPConstants::GLOBAL_INPUT_TOTAL_BITS>& data);

    // ---------------- Getter and Setter methods ------------------------------

    /**
    * @brief Retrieve the data from optical links.
    * @return Data from optical links.
    */
    const std::vector<uint64_t>& optLinkData() const;

    /**
    * @brief Set the data from optical links.
    * @param data Set the data of optical links.
    */
    void setOptLinkData(const std::vector<uint64_t>& data);

    // ---------------- Helper methods ----------------------------------------

    /**
    * @brief Get the global data in the form of a 1024 bitset
    * @return 1024 bitset for the optical data.
    */
    std::bitset<LVL1::CTPConstants::GLOBAL_INPUT_TOTAL_BITS> bitset() const;


    // ---------------- CTP simulation interface methods -----------------------

    /**
    * @brief Get the connector name prefix for the Global Trigger optical inputs.
    * @return Prefix string used to identify relevant connectors in the L1Menu (e.g. "GlobalOpt").
    */
    std::string connectorPrefix() const;

    /**
    * @brief Get the trigger line value at a given flat index within a named connector.
    * @param connName The connector name (e.g. "GlobalOpt0").
    * @param startBit The start bit position within the 128-bit connector word (connector-relative, not global TIP position).
    * @param nbits Number of bits encoding the value (from tl.nbits(), default 1).
    * @return The value read from nbits bits starting at startBit.
    * @throws std::out_of_range if the link or bits are outside the stored data.
    */
    unsigned int getMultiplicity(const std::string& connName, size_t startBit, size_t nbits = 1) const;


  }; // class GlobalCTP_v1

} // namespace xAOD

#endif // XAODTRIGGER_VERSIONS_GLOBALCTP_V1_H
