/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef XAODTRIGGER_VERSIONS_MUCTPIRESULT_V1_H
#define XAODTRIGGER_VERSIONS_MUCTPIRESULT_V1_H

// System include(s):
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

// EDM include(s):
#include "AthContainers/AuxElement.h"
#include "AthLinks/ElementLink.h"
#include "xAODTrigger/MuonRoIContainer.h"

// MUCTPI include(s):
#include "L1CTCommon/MUCTPI_Constants.h"
#include "L1CTCommon/MUCTPI_Dataformat.h"


namespace xAOD {

  /**
  * @class MUCTPIResult_v1
  * @brief This is the readout for the Phase-II MUCTPI
  *
  * It contains the decoded information of the MUCTPI ROB fragment:
  *   - The header and TTC information
  *   - The timeslice information (BCID, multiplicity flag and number of candidates of each slice)
  *   - The multiplicity bits sent to the CTP by each MSP in each slice
  *   - The per-candidate information not held in xAOD::MuonRoI (could change when final readout format is defined)
  *   - The link to the xAOD::MuonRoI of each candidate
  *
  * This version is provisional, as the MUCTPI readout format is not final, so it must not be written to any output before then
  *
  * Per-slice information is stored in flat vectors, one entry per slice of the readout window, in slice order
  *
  * Per-candidate information is stored in flat vectors, one entry per candidate in the event
  * The entries are grouped by timeslice in slice order
  * Slice s occupies numberOfCandidates(s) entries, after the entries of the earlier slices.
  * Each candidate has an ElementLink to its xAOD::MuonRoI
  *
  * The multiplicity bits are stored for every slice and every MSP, in slice order and then MSP order
  * The start bit and width of the multiplicity of each threshold come from the L1 menu
  */

  class MUCTPIResult_v1 : public SG::AuxElement {

  public:

    /**
    * @struct SliceInfo
    * @brief Information of one timeslice of the readout window and is only used to pass the information to initialize()
    */
    struct SliceInfo {
      // Multiplicity bits to be sent to CTP per MSP
      using MultiplicityBitsPerMSP = std::array<uint32_t, LVL1::MUCTPIDataformat::MUCTPI_TO_CTP_NUMBER_OF_WORDS>;

      uint16_t bcid{0};                                                                                // Timeslice BCID
      bool multiplicityFlag{false};                                                                    // Whether the slice has multiplicity data
      uint8_t numberOfCandidates{0};                                                                   // Number of candidates in the slice
      std::array<MultiplicityBitsPerMSP, LVL1::MUCTPIConstants::NUMBER_OF_MUON_SECTOR_PROCESSORS> multiplicityBits{}; // Multiplicity bits of each MSP
    };

    /**
    * @struct CandidateInfo
    * @brief Link to the xAOD::MuonRoI of one candidate and its information not held in it, only used by initialize()
    * This is subject to change when the final readout format is defined and what is included in the 64-bit xAOD::MuonRoI information is finalised
    */
    struct CandidateInfo {
      ElementLink<xAOD::MuonRoIContainer> muonRoILink; // Link to the xAOD::MuonRoI of the candidate
      uint8_t mspNumber{0};                            // MSP that the candidate was processed by (0=side A/MSP0, 1=side A/MSP1, 2=side C/MSP0, 3=side C/MSP1)
      uint8_t fibreNumber{0};                          // MUCTPI to Global readout fibre of the MSP that the candidate is read out on (0-2)
      uint8_t boardID{0};                              // Sector logic board ID (system, side and board number, as in the SL to MUCTPI header)
      bool globalFlag{false};                          // Global flag (whether the candidate is sent to Global)
      bool vetoFlag{false};                            // Veto flag (whether the candidate is vetoed by the MUCTPI)
      bool errorFlag{false};                           // Error flag (whether the candidate has an error in its processing)
    };

    //================================= INITIALISATION =================================

    /**
    * @brief Set the header and TTC information
    * @param offset Readout window offset (0-31)
    * @param window Readout window size (1-32)
    * @param triggerType Trigger type
    * @param triggerBCID Triggered BCID
    * @param orbitID Orbit ID
    * @param runNumber Run number
    * @param L1ID L1 identifier
    */
    void setHeader(uint8_t offset,
                   uint8_t window,
                   uint16_t triggerType = 0,
                   uint16_t triggerBCID = 0,
                   uint32_t orbitID = 0,
                   uint32_t runNumber = 0,
                   uint64_t L1ID = 0);

    /**
    * @brief Set the per-slice and per-candidate information (the header and TTC information is set with setHeader())
    * @param slices Information of every slice in the readout window, in slice order.
    * @param candidates Per-candidate information, grouped by slice in slice order and, within a slice, in the order of that slice's MuonRoIContainer
    */
    void initialize(const std::vector<SliceInfo>& slices, const std::vector<CandidateInfo>& candidates);

    //================================= HEADER AND TTC INFORMATION =================================

    /**
    * @brief Retrieve the readout window offset
    * @return Readout window offset
    */
    uint8_t offset() const;

    /**
    * @brief Set the readout window offset
    * @param offset Readout window offset to set
    */
    void setOffset(uint8_t offset);

    /**
    * @brief Retrieve the readout window size
    * @return Readout window size
    */
    uint8_t window() const;

    /**
    * @brief Set the readout window size
    * @param window Readout window size to set
    */
    void setWindow(uint8_t window);

    /**
    * @brief Retrieve the trigger type
    * @return Trigger type
    */
    uint16_t triggerType() const;

    /**
    * @brief Set the trigger type
    * @param triggerType Trigger type to set
    */
    void setTriggerType(uint16_t triggerType);

    /**
    * @brief Retrieve the triggered BCID
    * @return Triggered BCID
    */
    uint16_t triggerBCID() const;

    /**
    * @brief Set the triggered BCID
    * @param triggerBCID Triggered BCID to set
    */
    void setTriggerBCID(uint16_t triggerBCID);

    /**
    * @brief Retrieve the orbit ID
    * @return Orbit ID
    */
    uint32_t orbitID() const;

    /**
    * @brief Set the orbit ID
    * @param orbitID Orbit ID to set
    */
    void setOrbitID(uint32_t orbitID);

    /**
    * @brief Retrieve the run number
    * @return Run number
    */
    uint32_t runNumber() const;

    /**
    * @brief Set the run number
    * @param runNumber Run number to set
    */
    void setRunNumber(uint32_t runNumber);

    /**
    * @brief Retrieve the L1 identifier
    * @return L1 identifier
    */
    uint64_t L1ID() const;

    /**
    * @brief Set the L1 identifier
    * @param L1ID L1 identifier to set
    */
    void setL1ID(uint64_t L1ID);

    //================================= TIMESLICE INFORMATION =================================

    /**
    * @brief Retrieve the BCID of every timeslice
    * @return Timeslice BCIDs, one per slice
    */
    const std::vector<uint16_t>& timesliceBCIDs() const;

    /**
    * @brief Set the BCID of every timeslice
    * @param bcids Timeslice BCIDs to set, one per slice
    */
    void setTimesliceBCIDs(const std::vector<uint16_t>& bcids);

    /**
    * @brief Retrieve the multiplicity flag of every timeslice (stored as char, non-zero means set)
    * @return Multiplicity flags, one per slice
    */
    const std::vector<char>& timesliceMultiplicityFlags() const;

    /**
    * @brief Set the multiplicity flag of every timeslice
    * @param flags Multiplicity flags to set, one per slice
    */
    void setTimesliceMultiplicityFlags(const std::vector<char>& flags);

    /**
    * @brief Retrieve the number of candidates of every timeslice
    * @return Candidate counts, one per slice
    */
    const std::vector<uint8_t>& timesliceCandidateCounts() const;

    /**
    * @brief Set the number of candidates of every timeslice
    * @param counts Candidate counts to set, one per slice
    */
    void setTimesliceCandidateCounts(const std::vector<uint8_t>& counts);

    /**
    * @brief Retrieve the timeslice BCID
    * @param slice Index of the timeslice
    * @return Timeslice BCID
    */
    uint16_t timesliceBCID(unsigned int slice) const;

    /**
    * @brief Retrieve the multiplicity flag
    * @param slice Index of the timeslice
    * @return Multiplicity flag
    */
    bool multiplicityFlag(unsigned int slice) const;

    /**
    * @brief Retrieve the number of candidates in a timeslice
    * @param slice Index of the timeslice
    * @return The number of candidates in the timeslice
    */
    uint8_t numberOfCandidates(unsigned int slice) const;

    /**
    * @brief Retrieve the total number of candidates in the readout window
    * @return The total number of candidates
    */
    size_t totalNumberOfCandidates() const;

    /**
    * @brief Retrieve the index of the central (triggered) slice of the readout window
    * @return Central slice index (window()/2)
    */
    unsigned int centralSlice() const;

    //================================= MULTIPLICITY INFORMATION =================================

    /**
    * @brief Retrieve the multiplicity bits of every slice and MSP (by slice, then by MSP), in MUCTPI_TO_CTP_NUMBER_OF_WORDS 32-bit words each.
    *        MSP order: 0=side A/MSP0, 1=side A/MSP1, 2=side C/MSP0, 3=side C/MSP1.
    * @return Multiplicity bits
    */
    const std::vector<uint32_t>& multiplicityBits() const;

    /**
    * @brief Set the multiplicity bits of every slice and MSP (by slice, then by MSP)
    * @param words Multiplicity bits to set, in MUCTPI_TO_CTP_NUMBER_OF_WORDS 32-bit words per slice and MSP
    */
    void setMultiplicityBits(const std::vector<uint32_t>& words);

    /**
    * @brief Check whether multiplicity data is available for a given slice and MSP.
    * @param slice Index of the timeslice
    * @param msp Index of the MSP (0-3)
    * @return True if multiplicity data is available
    */
    bool hasMultiplicities(unsigned int slice, unsigned int msp) const;

    /**
    * @brief Get the multiplicity of one muon threshold, for a given MSP, in the central slice of the readout window
    * TODO: The CTP simulation will read only MSP 0 with the defaults, until it merges the multiplicities of the 4 MSPs itself
    * @param connName The connector name
    * @param startBit The start bit within the multiplicity bits of an MSP
    * @param nBits The width of the multiplicity in bits
    * @param msp Index of the MSP to get the multiplicity from
    * @return The multiplicity value, or 0 if no multiplicity data is available for the central slice and this MSP
    */
    unsigned int getMultiplicity(const std::string& connName,
                                 size_t startBit,
                                 unsigned int nBits,
                                 unsigned int msp = 0) const;

    /**
    * @brief Get the multiplicity of one muon threshold, for a given MSP and slice
    * @param connName The connector name
    * @param startBit The start bit within the multiplicity bits of an MSP
    * @param nBits The width of the multiplicity in bits
    * @param msp Index of the MSP to get the multiplicity from
    * @param slice Index of the timeslice to get the multiplicity from
    * @return The multiplicity value, or 0 if no multiplicity data is available for this slice and MSP
    */
    unsigned int getMultiplicity(const std::string& connName,
                                 size_t startBit,
                                 unsigned int nBits,
                                 unsigned int msp,
                                 unsigned int slice) const;

    /**
    * @brief Find where one of the multiplicity bits is stored in the 32-bit words of an MSP
    * @param i The multiplicity bit (0 to MUCTPI_TO_CTP_NUMBER_OF_MULTIPLICITY_BITS-1)
    * @return Index of the word among the MUCTPI_TO_CTP_NUMBER_OF_WORDS words of the MSP, and the position of the bit in that word
    */
    static std::pair<size_t, unsigned int> multiplicityBitPosition(size_t i);

    /**
    * @brief Get the connector name prefix for the MUCTPI input to the CTP
    * @return Prefix string used to identify relevant connectors in the L1Menu
    */
    std::string connectorPrefix() const;

    //================================= PER-CANDIDATE INFORMATION =================================

    /**
    * @brief Retrieve the link to the xAOD::MuonRoI of every candidate (flat, grouped by slice)
    * @return Link to the xAOD::MuonRoI of every candidate
    */
    const std::vector<ElementLink<xAOD::MuonRoIContainer>>& candidateMuonRoILinks() const;

    /**
    * @brief Set the link to the xAOD::MuonRoI of every candidate (flat, grouped by slice)
    * @param links Links to set
    */
    void setCandidateMuonRoILinks(const std::vector<ElementLink<xAOD::MuonRoIContainer>>& links);

    /**
    * @brief Retrieve the MSP number of every candidate (flat, grouped by slice; 0=side A/MSP0, 1=side A/MSP1, 2=side C/MSP0, 3=side C/MSP1)
    * @return MSP number of every candidate
    */
    const std::vector<uint8_t>& candidateMSPNumbers() const;

    /**
    * @brief Set the MSP number of every candidate (flat, grouped by slice)
    * @param mspNumbers MSP numbers to set
    */
    void setCandidateMSPNumbers(const std::vector<uint8_t>& mspNumbers);

    /**
    * @brief Retrieve the MUCTPI to Global readout fibre number of every candidate (flat, grouped by slice; 0-2)
    *        Note that this is not the SL input fiber ID
    * @return Readout fibre number of every candidate
    */
    const std::vector<uint8_t>& candidateFibreNumbers() const;

    /**
    * @brief Set the MUCTPI to Global readout fibre number of every candidate (flat, grouped by slice)
    * @param fibreNumbers Readout fibre numbers to set
    */
    void setCandidateFibreNumbers(const std::vector<uint8_t>& fibreNumbers);

    /**
    * @brief Retrieve the sector logic board ID of every candidate (flat, grouped by slice)
    * @return Sector logic board ID of every candidate
    */
    const std::vector<uint8_t>& candidateBoardIDs() const;

    /**
    * @brief Set the sector logic board ID of every candidate (flat, grouped by slice)
    * @param boardIDs Sector logic board IDs to set
    */
    void setCandidateBoardIDs(const std::vector<uint8_t>& boardIDs);

    /**
    * @brief Retrieve the global flag of every candidate (flat, grouped by slice; stored as char, non-zero means set)
    * @return Global flag of every candidate
    */
    const std::vector<char>& candidateGlobalFlags() const;

    /**
    * @brief Set the global flag of every candidate (flat, grouped by slice)
    * @param flags Global flags to set
    */
    void setCandidateGlobalFlags(const std::vector<char>& flags);

    /**
    * @brief Retrieve the veto flag of every candidate (flat, grouped by slice; stored as char, non-zero means set)
    * @return Veto flag of every candidate
    */
    const std::vector<char>& candidateVetoFlags() const;

    /**
    * @brief Set the veto flag of every candidate (flat, grouped by slice)
    * @param flags Veto flags to set
    */
    void setCandidateVetoFlags(const std::vector<char>& flags);

    /**
    * @brief Retrieve the error flag of every candidate (flat, grouped by slice; stored as char, non-zero means set)
    * @return Error flag of every candidate
    */
    const std::vector<char>& candidateErrorFlags() const;

    /**
    * @brief Set the error flag of every candidate (flat, grouped by slice)
    * @param flags Error flags to set
    */
    void setCandidateErrorFlags(const std::vector<char>& flags);

    /**
    * @brief Retrieve the link to the xAOD::MuonRoI of a candidate
    * @param slice Index of the timeslice
    * @param cand Index of the candidate within the timeslice
    * @return Link to the xAOD::MuonRoI of the candidate
    */
    const ElementLink<xAOD::MuonRoIContainer>& candidateMuonRoILink(unsigned int slice, unsigned int cand) const;

    /**
    * @brief Retrieve the MuonRoIContainer of a slice, found from the link of its first candidate
    * @param slice Index of the timeslice
    * @return Pointer to the MuonRoIContainer, or nullptr if the slice has no candidates or the link cannot be resolved
    */
    const xAOD::MuonRoIContainer* sliceContainer(unsigned int slice) const;

    /**
    * @brief Retrieve the xAOD::MuonRoI of a candidate
    * @param slice Index of the timeslice
    * @param cand Index of the candidate within the timeslice
    * @return Pointer to the xAOD::MuonRoI, or nullptr if the link of the candidate is invalid
    */
    const xAOD::MuonRoI* candidate(unsigned int slice, unsigned int cand) const;

    /**
    * @brief Retrieve the MSP number of a candidate
    * @param slice Index of the timeslice
    * @param cand Index of the candidate within the timeslice
    * @return MSP number (0=side A/MSP0, 1=side A/MSP1, 2=side C/MSP0, 3=side C/MSP1)
    */
    uint8_t candidateMSPNumber(unsigned int slice, unsigned int cand) const;

    /**
    * @brief Retrieve the MUCTPI to Global readout fibre number of a candidate
    * @param slice Index of the timeslice
    * @param cand Index of the candidate within the timeslice
    * @return Readout fibre number (0-2)
    */
    uint8_t candidateFibreNumber(unsigned int slice, unsigned int cand) const;

    /**
    * @brief Retrieve the sector logic board ID of a candidate
    * @param slice Index of the timeslice
    * @param cand Index of the candidate within the timeslice
    * @return Board ID
    */
    uint8_t candidateBoardID(unsigned int slice, unsigned int cand) const;

    /**
    * @brief Retrieve the global flag of a candidate
    * @param slice Index of the timeslice
    * @param cand Index of the candidate within the timeslice
    * @return Global flag
    */
    bool candidateGlobalFlag(unsigned int slice, unsigned int cand) const;

    /**
    * @brief Retrieve the veto flag of a candidate
    * @param slice Index of the timeslice
    * @param cand Index of the candidate within the timeslice
    * @return Veto flag
    */
    bool candidateVetoFlag(unsigned int slice, unsigned int cand) const;

    /**
    * @brief Retrieve the error flag of a candidate
    * @param slice Index of the timeslice
    * @param cand Index of the candidate within the timeslice
    * @return Error flag
    */
    bool candidateErrorFlag(unsigned int slice, unsigned int cand) const;

    /**
    * @brief Retrieve the pT of a candidate from its xAOD::MuonRoI, as given by xAOD::MuonRoI::pt()
    * @param slice Index of the timeslice
    * @param cand Index of the candidate within the timeslice
    * @return Candidate pT in GeV
    */
    float candidatePt(unsigned int slice, unsigned int cand) const;

    //================================= ISSUE CHECKING =================================

    /**
    * @brief Check the object for issues: contents inconsistent with each other or with the readout data format
    * @return A vector of messages, one per issue, which is empty if there are none and the contents can be accessed safely
    */
    std::vector<std::string> checkForIssues() const;

    //================================= PRINT OBJECT INFORMATION =================================

    /**
    * @brief Print the MUCTPI readout information
    * @return String holding all the information
    */
    std::string dump() const;

  private:

    //================================= PRIVATE HELPER FUNCTIONS =================================

    // Shorter names for the L1CTCommon constants used in the implementation
    static constexpr size_t NUMBER_OF_MSPS = LVL1::MUCTPIConstants::NUMBER_OF_MUON_SECTOR_PROCESSORS;
    static constexpr size_t NUMBER_OF_FIBRES_PER_MSP = LVL1::MUCTPIConstants::NUMBER_OF_READOUT_FIBRES_PER_MSP;
    static constexpr size_t WORDS_PER_MSP = LVL1::MUCTPIDataformat::MUCTPI_TO_CTP_NUMBER_OF_WORDS;
    static constexpr size_t BITS_PER_WORD = LVL1::MUCTPIDataformat::MUCTPI_TO_CTP_BITS_PER_WORD;
    static constexpr size_t NUMBER_OF_MULTIPLICITIES = LVL1::MUCTPIDataformat::MUCTPI_TO_CTP_NUMBER_OF_MULTIPLICITIES;
    static constexpr unsigned int BITS_PER_MULTIPLICITY = LVL1::MUCTPIDataformat::MUCTPI_TO_CTP_BITS_PER_MULTIPLICITY;
    static constexpr size_t NUMBER_OF_MULTIPLICITY_BITS = LVL1::MUCTPIDataformat::MUCTPI_TO_CTP_NUMBER_OF_MULTIPLICITY_BITS;

    /**
    * @brief Get the index of a slice and MSP in the vectors with one entry per slice and MSP
    * @param slice Index of the timeslice
    * @param msp MSP index (0-3)
    * @return The index, by slice and then by MSP
    */
    static size_t mspIndex(unsigned int slice, unsigned int msp);

    /**
    * @brief Retrieve the index of a candidate in the flat per-candidate vectors
    * @param slice Index of the timeslice
    * @param cand Index of the candidate within the timeslice
    * @return Index in the per-candidate vectors
    */
    size_t candidateIndex(unsigned int slice, unsigned int cand) const;

    /**
    * @brief Retrieve the index of the first word of a given slice and MSP in the flat multiplicity bits
    * @param slice Index of the timeslice
    * @param msp Index of the MSP (0-3)
    * @return Index in the multiplicity bits. The MUCTPI_TO_CTP_NUMBER_OF_WORDS words of the slice and MSP start at this index.
    */
    size_t multiplicityWordIndex(unsigned int slice, unsigned int msp) const;

    /**
    * @brief Get a specific bit from the multiplicity bits sent from the MUCTPI to the CTP (per slice, per MSP)
    * @param i The bit to retrieve (0 to MUCTPI_TO_CTP_NUMBER_OF_MULTIPLICITY_BITS-1)
    * @param slice Timeslice to extract the multiplicity bit from
    * @param msp Index of the MSP (0-3) to extract the multiplicity bit from
    * @return Value of the specified bit, or false if no multiplicity data is available for this slice/MSP
    */
    bool getBit(size_t i, unsigned int slice, unsigned int msp) const;

    /**
    * @brief Print the header/TTC information block (offset, window, trigger type, BCID, orbit, run, L1ID)
    * @return String filled with header/TTC information
    */
    std::string printHeaderAndTTCInfo() const;

    /**
    * @brief Print the timeslice header information for a given slice
    * @param slice Timeslice index to print
    * @return String filled with timeslice header information
    */
    std::string printTimesliceHeader(unsigned int slice) const;

    /**
    * @brief Print the multiplicities of every MSP with data for a given slice
    * @param slice Timeslice index to print
    * @return String filled with the multiplicities, or an empty string if no multiplicity data is available for this slice
    */
    std::string printMultiplicities(unsigned int slice) const;

    /**
    * @brief Print the candidate list for a given slice
    * @param slice Timeslice index to print
    * @return String filled with candidate information
    */
    std::string printCandidates(unsigned int slice) const;

    /**
    * @brief Check the size of a stored vector
    * @param issues Vector to which a message is added if the size is not the expected one
    * @param name Name of the stored vector
    * @param size Size of the stored vector
    * @param expected Expected size
    * @return True if the size is the expected one, false otherwise
    */
    static bool checkSize(std::vector<std::string>& issues, std::string_view name, size_t size, size_t expected);

    /**
    * @brief Check that the readout window offset and size are within the ranges of the readout data format
    * @param issues Vector to which a message is added for each issue found
    */
    void checkReadoutWindow(std::vector<std::string>& issues) const;

    /**
    * @brief Check that the per-slice vectors have one entry per slice (and MSP and word, for the multiplicities)
    * @param issues Vector to which a message is added for each issue found
    * @return True if all the per-slice vectors have the expected sizes, false otherwise
    */
    bool checkSliceSizes(std::vector<std::string>& issues) const;

    /**
    * @brief Check that slices without multiplicity data have no bits set, and that the unused bits are 0
    * @param issues Vector to which a message is added for each issue found
    */
    void checkMultiplicities(std::vector<std::string>& issues) const;

    /**
    * @brief Check the number of candidates per slice, the sizes of the per-candidate vectors, and the MSP and fibre numbers
    * @param issues Vector to which a message is added for each issue found
    */
    void checkCandidates(std::vector<std::string>& issues) const;

  }; // class MUCTPIResult_v1

} // namespace xAOD

#endif // XAODTRIGGER_VERSIONS_MUCTPIRESULT_V1_H
