/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef XAODTRIGL1MUON_VERSIONS_SECTORLOGICCANDDATA_V1_H
#define XAODTRIGL1MUON_VERSIONS_SECTORLOGICCANDDATA_V1_H

// System include(s):
#include <cstdint>
#include <string>
#include <cmath>
#include <vector>

// EDM include(s):
#include "AthContainers/AuxElement.h"

namespace xAOD {


  class SectorLogicCandData_v1 : public SG::AuxElement {

   public:

    /**
    * @enum MuonSystem
    * @brief Identifies the muon detector system
    */
    enum MuonSystem { RPC, TGC };

    /**
    * @enum Side
    * @brief Detector side (A or C)
    */
    enum Side { A, C };

    /**
    * @enum Msp
    * @brief Muon Sector Processor identifier
    */
    enum MSP { MSP_0, MSP_1};

    /**
    * @brief Default constructor
    */
    SectorLogicCandData_v1();

    /**
    * @brief Initialise the object given some input data
    * @param data Input data
    * @param offset BCID offset to know which timeslice the candidate is associated to
    * @param bID Board ID
    * @param fID Fiber ID (index of the link from the sector logic board that the candidate arrived on; RPC: 0-1, TGC: 0-2)
    */
    void initialize(const std::vector<uint32_t>& data, int offset, uint16_t bID, uint16_t fID);

    /**
    * @brief Get the information stored in the SectorLogicCandData_v1 object.
    * @return String holding all the object's information.
    */
    const std::string dump() const;

    /**
    * @brief Retrieve the candidate word (first 32-bits)
    * @return Candidate word
    */
    uint32_t candWord() const;

    /**
    * @brief Set the candidate word (first 32-bits)
    * @param word Candidate word to set
    */
    void setCandWord(uint32_t word);

    /**
    * @brief Retrieve the candidate extra word (second 32-bits)
    * @return Candidate extra word
    */
    uint32_t candExtraWord() const;

    /**
    * @brief Set the candidate extra word (second 32-bits)
    * @param word Candidate extra word to set
    */
    void setCandExtraWord(uint32_t word);
    
    /**
    * @brief Retrieve the board ID
    * @return Board ID
    */
    uint16_t boardID() const;

    /**
    * @brief Set the board ID
    * @param id Board ID to set
    */
    void setBoardID(uint16_t id);

    /**
    * @brief Retrieve the fiber ID
    * @return Fiber ID
    */
    uint16_t fiberID() const;

    /**
    * @brief Set the fiber ID
    * @param id Fiber ID to set
    */
    void setFiberID(uint16_t id);

    /**
    * @brief Retrieve the muon system
    * @return Muon system (RPC or TGC)
    */
    MuonSystem system() const;

    /**
    * @brief Retrieve detector side
    * @return Detector side (A or C)
    */
    Side side() const;

    /**
    * @brief Retrieve the identifier of the MSP that processes this candidate
    * @return MSP identifier (index of the MSP within the side)
    * @throw std::out_of_range if the board number is not valid (see hasValidBoardNumber)
    */
    MSP msp() const;

    /**
    * @brief Retrieve the sector logic board number
    * @return Sector logic board number (RPC: 0-17, TGC: 0-23, board 0 covers trigger sector 0)
    */
    uint16_t boardNumber() const;

    /**
    * @brief Check whether the sector logic board number is in the valid range for the muon system
    * @return true if the board number is 0-17 for RPC or 0-23 for TGC
    */
    bool hasValidBoardNumber() const;

    /**
    * @brief Check whether the fiber ID is in the valid range for the sector logic board
    * @return true if the fiber ID is 0-1 for RPC (0 for the boards of the split sectors 10 and 14) or 0-2 for TGC
    */
    bool hasValidFiberID() const;

    /**
    * @brief Check the candidate for contents that are not allowed by the SL to MUCTPI data format
    * @return One message per issue, empty if the candidate has no issue
    */
    std::vector<std::string> checkForIssues() const;

    /**
    * @brief Retrieve the front-panel position within its MSP of the SL link that the candidate arrived on
    * @return Link position (0-51)
    * @throw std::out_of_range if the board number or the fiber ID is not valid (see hasValidBoardNumber, hasValidFiberID)
    */
    unsigned mspLinkPosition() const;

    /**
    * @brief Get the name of a muon system
    * @param system Muon system (RPC or TGC)
    * @return "RPC" or "TGC"
    */
    static std::string systemName(MuonSystem system);

    /**
    * @brief Get the name of a detector side
    * @param side Detector side (A or C)
    * @return "A" or "C"
    */
    static std::string sideName(Side side);

    /**
    * @brief Retrieve the bunch crossing identifier offset
    * @return Bunch crossing identifier offset
    */
    int BCIDOffset() const;

    /**
    * @brief Set the bunch crossing identifier offset
    * @param offset Bunch crossing identifier offset to set
    */
    void setBCIDOffset(int offset);

    /**
    * @brief Retrieve the veto flag
    * @return Veto flag
    */
    unsigned short veto() const;

    /**
    * @brief Set the veto flag
    * @param veto Veto flag to set
    */
    void setVeto(unsigned short veto);

    /**
    * @brief Retrieve the bits for the raw pT value
    * @return The bits for raw pT value
    */
    uint32_t rawPt() const;

    /**
    * @brief Retrieve the pT value in GeV
    * @return The pT value in GeV
    */
    float pT() const;

    /**
    * @brief Retrieve the charge
    * @return The charge
    */
    uint32_t charge() const;

    /**
    * @brief Retrieve the bits for the position in phi
    * @return The bits for the position in phi
    */
    uint32_t rawPhi() const;

    /**
    * @brief Retrieve the position in phi
    * @return The position in phi
    */
    float phi() const;

    /**
    * @brief Retrieve the bits for the position in eta
    * @return The bits for the position in eta
    */
    uint32_t rawEta() const;

    /**
    * @brief Retrieve the position in eta
    * @return The position in eta
    */
    float eta() const;

    /**
    * @brief Retrieve the coincidence type information (4-bit CoinType field; its meaning depends on the system)
    * @return The 4-bit CoinType field
    */
    uint32_t coinType() const;

    /**
    * @brief Retrieve the RPC coincidence type of a barrel candidate (CoinType 1st-3rd bit [0-2])
    * @return 0 = RPC0-RPC3, 1 = RPC0-RPC1-RPC2, 2 = RPC0-RPC1-RPC3, 3 = RPC0-RPC2-RPC3, 4 = RPC1-RPC2-RPC3,
    *         5 = RPC0-RPC1-RPC2-RPC3, 6 = RPC0 only; 0 for a TGC candidate
    */
    uint32_t rpcCoinType() const;

    /**
    * @brief Retrieve the NSW flag of an endcap candidate (CoinType bit [0])
    * @return The NSW flag (unused bits should be always 1); 0 for an RPC candidate
    */
    uint32_t nswCoin() const;

    /**
    * @brief Retrieve the RPC BIS78 flag of an endcap candidate (CoinType bit [1])
    * @return The RPC BIS78 flag (unused bits should be always 1); 0 for an RPC candidate
    */
    uint32_t rpcBis78Coin() const;

    /**
    * @brief Retrieve the TGC-EIL4 flag of an endcap candidate (CoinType bit [2])
    * @return The TGC-EIL4 flag (unused bits should be always 1); 0 for an RPC candidate
    */
    uint32_t tgcEil4Coin() const;

    /**
    * @brief Retrieve the Tile coincidence flag (CoinType bit [3], barrel and endcap)
    * @return The Tile coincidence flag
    */
    uint32_t tileCoin() const;

    /**
    * @brief Retrieve whether the candidate was processed by MDTTP
    * @return 1 if the candidate was processed by MDTTP, 0 if only by RPC/TGC
    */
    uint32_t isMDT() const;

    /**
    * @brief Retrieve the good magnetic field flag
    * @return 1 if the candidate is in a good magnetic field region, 0 otherwise
    */
    uint32_t magFlag() const;

    /**
    * @brief Retrieve the pT threshold
    * @return The highest pT threshold passed (1-15), or 0 for no candidate
    */
    uint32_t ptThresh() const;

  private:

    // Needed for converting from bits to float for eta and phi
    static constexpr float ETA_MIN = -2.7f;
    static constexpr float ETA_MAX =  2.7f;
    static constexpr float ETA_MAX_RAW = 16383.0f;
    static constexpr float PHI_MAX = 2.0f * M_PI;
    static constexpr float PHI_MAX_RAW = 511.0f;

    /**
    * @brief Get the number of sector logic boards of a muon system
    * @param system Muon system (RPC or TGC)
    * @return Number of boards (RPC: 18, TGC: 24)
    */
    static uint16_t numberOfBoards(MuonSystem system);

    /**
    * @brief Get the number of links from one sector logic board to the MUCTPI
    * @param system Muon system (RPC or TGC)
    * @param boardNumber Board number, an invalid RPC board number gives the largest number of links of an RPC board
    * @return Number of links (RPC: 2, or 1 for the two boards of each of the split sectors 10 and 14, TGC: 3)
    */
    static uint16_t numberOfLinks(MuonSystem system, uint16_t boardNumber);

  }; // class SectorLogicCandData_v1

} // namespace xAOD

// Declare the inheritance of the class:
#include "xAODCore/BaseInfo.h"
SG_BASE( xAOD::SectorLogicCandData_v1, SG::AuxElement );

#endif // XAODTRIGL1MUON_VERSIONS_SECTORLOGICCANDDATA_V1_H
