/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/


// xAOD include(s):
#include "xAODCore/AuxStoreAccessorMacros.h"

// Local include(s):
#include "xAODTrigL1Muon/versions/SectorLogicCandData_v1.h"

// Trigger include(s):
#include "L1CTCommon/MUCTPI_Constants.h"
#include "L1CTCommon/MUCTPI_Dataformat.h"
// System include(s):
#include <sstream>
#include <stdexcept>

namespace xAOD {

   // Default constructor just creates empty AuxElement
   SectorLogicCandData_v1::SectorLogicCandData_v1()
      : SG::AuxElement() {
   }

   // Intitialise using input bits from RPC & TGC SL
   void SectorLogicCandData_v1::initialize(const std::vector<uint32_t>& data, int offset, uint16_t bID, uint16_t fID) {
      
      // Check input format
      if (data.size() != 2) {
         setCandWord(0);
         setCandExtraWord(0);
      } else {
         setCandWord(data[0]);
         setCandExtraWord(data[1]);
      }
      setBoardID(bID);        // Set the board ID to provide information of where the candidate originates (i.e. what SL board)
      setFiberID(fID);        // Set the fiber ID to provide information of what link the candidate arrives on
      setVeto(0);             // Always initialise candidate with no veto -> veto comes from overlap handling
      setBCIDOffset(offset);  // Set the BCID offset, i.e. which timeslice it is associated to

   }

   // Save the information of the object to a string. Useful for debugging.
   // Dump function with padded hex for all fields
   const std::string SectorLogicCandData_v1::dump() const {
      std::ostringstream s;
      s << "\n*BEGIN* xAOD::SectorLogicCandData" << std::endl;
      s << "   System:                            " << systemName(system()) << std::endl;
      s << "   Side:                              " << sideName(side()) << std::endl;
      s << "   MSP:                               " << (hasValidBoardNumber() ? (msp() ? "MSP_1" : "MSP_0") : "invalid board number") << std::endl;
      s << "   Board ID:                          " << boardID() << std::endl;
      s << "   Board Number:                      " << boardNumber() << std::endl;
      s << "   Fiber ID:                          " << fiberID() << std::endl;
      s << "   Veto:                              " << veto() << std::endl;
      s << "   BCID offset:                       " << BCIDOffset() << std::endl;
      s << "   Position in phi:                   " << phi() << std::endl;
      s << "   Position in eta:                   " << eta() << std::endl;
      s << "   pT value:                          " << pT() << " GeV" << std::endl;
      s << "   pT threshold:                      " << ptThresh() << std::endl;
      s << "   Charge:                            " << (charge() ? "Positive" : "Negative") << std::endl;
      s << "   Processed by MDT or RPC/TGC:       " << (isMDT() ? "MDT" : "RPC/TGC") << std::endl;
      s << "   Good magnetic field region:        " << (magFlag() ? "Yes" : "No") << std::endl;
      s << "   Coincidence type [0:15]:           " << coinType() << std::endl;
      if (system() == RPC) {
         s << "   RPC coincidence type:              " << rpcCoinType() << std::endl;
      } else {
         s << "   NSW/BIS78/EIL4 flags:              " << nswCoin() << " / " << rpcBis78Coin() << " / " << tgcEil4Coin() << std::endl;
      }
      s << "   Presence of Tile coincidence:      " << (tileCoin() ? "Yes" : "No") << std::endl;
      const std::vector<std::string> issues = checkForIssues();
      s << "   Valid:                             " << (issues.empty() ? "Yes" : "No") << std::endl;
      for (const std::string& issue : issues) {
         s << "   Issue:                             " << issue << std::endl;
      }
      s << "*END* xAOD::SectorLogicCandData" << std::endl;
      return s.str();
   }

   // Get/set candidate word information
   AUXSTORE_PRIMITIVE_SETTER_AND_GETTER(SectorLogicCandData_v1, uint32_t, candWord, setCandWord)

   // Get/set the extra candidate word information
   AUXSTORE_PRIMITIVE_SETTER_AND_GETTER(SectorLogicCandData_v1, uint32_t, candExtraWord, setCandExtraWord)

   // Get/set the BoardID
   AUXSTORE_PRIMITIVE_SETTER_AND_GETTER(SectorLogicCandData_v1, uint16_t, boardID, setBoardID)

   // Get/set the FiberID
   AUXSTORE_PRIMITIVE_SETTER_AND_GETTER(SectorLogicCandData_v1, uint16_t, fiberID, setFiberID)

   // Get/set the BCID offset
   AUXSTORE_PRIMITIVE_SETTER_AND_GETTER(SectorLogicCandData_v1, int, BCIDOffset, setBCIDOffset)

   // Get/set the veto flag from overlap handling
   AUXSTORE_PRIMITIVE_SETTER_AND_GETTER(SectorLogicCandData_v1, unsigned short, veto, setVeto)

   // Get the muon system (RPC/TGC) for the candidate
   SectorLogicCandData_v1::MuonSystem SectorLogicCandData_v1::system() const {
      const uint16_t sysBit = (boardID() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_BOARD_ID_SYSTEM_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_BOARD_ID_SYSTEM_MASK;
      return sysBit ? TGC : RPC;
   }

   // Get the detector hemisphere (A/C) for the candidate
   SectorLogicCandData_v1::Side SectorLogicCandData_v1::side() const {
      const uint16_t sideBit = (boardID() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_BOARD_ID_SIDE_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_BOARD_ID_SIDE_MASK;
      return sideBit ? C : A;
   }

   // Get the index of the MSP associated with the candidate
   SectorLogicCandData_v1::MSP SectorLogicCandData_v1::msp() const {
      if (!hasValidBoardNumber()) {
         throw std::out_of_range("SectorLogicCandData_v1::msp(): invalid sector logic board number " + std::to_string(boardNumber()) + " for " + systemName(system()));
      }
      const uint8_t mspIndex = (system() == TGC) ? LVL1::MUCTPIConstants::TGC_SL_BOARD_TO_MSP[boardNumber()] : LVL1::MUCTPIConstants::RPC_SL_BOARD_TO_MSP[boardNumber()];
      return mspIndex ? MSP_1 : MSP_0;
   }

   // Check that the sector logic board number is in the valid range (RPC: 0-17, TGC: 0-23)
   bool SectorLogicCandData_v1::hasValidBoardNumber() const {
      return boardNumber() < numberOfBoards(system());
   }

   // Check that the fiber ID is in the valid range of the board (RPC: 0-1 or 0 for the split sectors, TGC: 0-2)
   bool SectorLogicCandData_v1::hasValidFiberID() const {
      return fiberID() < numberOfLinks(system(), boardNumber());
   }

   // Check the candidate for contents that are not allowed by the SL to MUCTPI data format, with one message per issue
   std::vector<std::string> SectorLogicCandData_v1::checkForIssues() const {
      std::vector<std::string> issues;
      const std::string name = systemName(system());
      if (!hasValidBoardNumber()) {
         issues.push_back("Invalid sector logic board number " + std::to_string(boardNumber())
                           + " for " + name + " (valid: 0-" + std::to_string(numberOfBoards(system()) - 1) + ")");
      }
      if (!hasValidFiberID()) {
         issues.push_back("Invalid fiber ID " + std::to_string(fiberID()) + " for " + name
                           + " (valid: 0-" + std::to_string(numberOfLinks(system(), boardNumber()) - 1) + ")");
      }
      return issues;
   }

   // Get the front-panel position (0-51) within the MSP of the candidate's SL link
   // This is the board's first link plus the fiber ID
   unsigned SectorLogicCandData_v1::mspLinkPosition() const {
      if (!hasValidBoardNumber() || !hasValidFiberID()) {
         throw std::out_of_range("SectorLogicCandData_v1::mspLinkPosition(): invalid board number " + std::to_string(boardNumber())
                                  + " or fiber ID " + std::to_string(fiberID()) + " for " + systemName(system()));
      }
      const uint16_t board = boardNumber();
      if (system() == TGC){
        constexpr std::size_t tgcEnd = std::size(LVL1::MUCTPIConstants::TGC_SL_BOARD_TO_MSP_FIRST_LINK);
        if (board >=tgcEnd){
          throw std::out_of_range("SectorLogicCandData_v1::mspLinkPosition(): TGC board is out of range");
        }
        const unsigned firstLink = LVL1::MUCTPIConstants::TGC_SL_BOARD_TO_MSP_FIRST_LINK[board];
        return firstLink + fiberID();;
      }
      constexpr std::size_t rpcEnd = std::size(LVL1::MUCTPIConstants::RPC_SL_BOARD_TO_MSP_FIRST_LINK);
      if (board >= rpcEnd){
        throw std::out_of_range("SectorLogicCandData_v1::mspLinkPosition(): RPC board is out of range");
      }
      const unsigned firstLink = LVL1::MUCTPIConstants::RPC_SL_BOARD_TO_MSP_FIRST_LINK[board];
      return firstLink + fiberID();
   }

   // Number of sector logic boards of a muon system
   uint16_t SectorLogicCandData_v1::numberOfBoards(MuonSystem system) {
      return (system == TGC) ? LVL1::MUCTPIConstants::NUMBER_OF_TGC_SL_BOARDS : LVL1::MUCTPIConstants::NUMBER_OF_RPC_SL_BOARDS;
   }

   // Number of links from one sector logic board to the MUCTPI
   // An invalid RPC board number gets the largest number of links of an RPC board
   uint16_t SectorLogicCandData_v1::numberOfLinks(MuonSystem system, uint16_t boardNumber) {
      if (system == TGC) return LVL1::MUCTPIConstants::NUMBER_OF_LINKS_PER_TGC_SL;
      if (boardNumber >= LVL1::MUCTPIConstants::NUMBER_OF_RPC_SL_BOARDS) {
         return LVL1::MUCTPIConstants::NUMBER_OF_LINKS_PER_RPC_SL;
      }
      return LVL1::MUCTPIConstants::RPC_SL_BOARD_NUMBER_OF_LINKS[boardNumber];
   }

   // Name of a muon system
   std::string SectorLogicCandData_v1::systemName(MuonSystem system) {
      return (system == TGC) ? "TGC" : "RPC";
   }

   // Name of a detector side
   std::string SectorLogicCandData_v1::sideName(Side side) {
      return (side == C) ? "C" : "A";
   }

   // Get the sector logic board number of the candidate (RPC: 0-17, TGC: 0-23; board 0 covers trigger sector 0)
   uint16_t SectorLogicCandData_v1::boardNumber() const {
      return (boardID() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_BOARD_ID_NUMBER_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_BOARD_ID_NUMBER_MASK;
   }

   // Get bits for the pT value from word
   uint32_t SectorLogicCandData_v1::rawPt() const {
      return (candWord() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_PT_VAL_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_PT_VAL_MASK;
   }

   // Get float pT value from raw pT bits (steps of 0.5 GeV)
   float SectorLogicCandData_v1::pT() const {
      return static_cast<float>(rawPt()) * LVL1::MUCTPIDataformat::SL_TO_MUCTPI_PT_BIN_WIDTH_GEV;
   }

   // Get the Charge from word
   uint32_t SectorLogicCandData_v1::charge() const {
      return (candWord() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_CHARGE_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_CHARGE_MASK;
   }

   // Get bits for phi position from word
   uint32_t SectorLogicCandData_v1::rawPhi() const {
      return (candWord() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_PHI_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_PHI_MASK;
   }

   // Get float phi value from phi bits
   float SectorLogicCandData_v1::phi() const {
      return (static_cast<float>(rawPhi()) / PHI_MAX_RAW) * PHI_MAX;
   }

   // Get bits for eta position from word
   uint32_t SectorLogicCandData_v1::rawEta() const {
      return (candWord() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_ETA_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_ETA_MASK;
   }

   // Get float eta value from eta bits
   float SectorLogicCandData_v1::eta() const {
      return ETA_MIN + (static_cast<float>(rawEta()) / ETA_MAX_RAW) * (ETA_MAX - ETA_MIN);
   }

   // Get the pT threshold from word
   uint32_t SectorLogicCandData_v1::ptThresh() const {
      return (candExtraWord() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_PT_THRESHOLD_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_PT_THRESHOLD_MASK;
   }

   // Get the isMDT flag from word
   uint32_t SectorLogicCandData_v1::isMDT() const {
      return (candExtraWord() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_MDT_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_MDT_MASK;
   }

   // Get the good magnetic field flag from word
   uint32_t SectorLogicCandData_v1::magFlag() const {
      return (candExtraWord() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_MAG_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_MAG_MASK;
   }

   // Get the coincidence type information (4-bit CoinType field) from word
   uint32_t SectorLogicCandData_v1::coinType() const {
      return (candExtraWord() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_COINTYPE_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_COINTYPE_MASK;
   }

   // Get the RPC coincidence type of a barrel candidate (CoinType bits [0-2]); 0 for TGC candidates
   uint32_t SectorLogicCandData_v1::rpcCoinType() const {
      if (system() != RPC) return 0;
      return (coinType() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_COINTYPE_RPC_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_COINTYPE_RPC_MASK;
   }

   // Get the NSW flag of an endcap candidate (CoinType bit [0]); 0 for RPC candidates
   uint32_t SectorLogicCandData_v1::nswCoin() const {
      if (system() != TGC) return 0;
      return (coinType() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_COINTYPE_NSW_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_COINTYPE_NSW_MASK;
   }

   // Get the RPC BIS78 flag of an endcap candidate (CoinType bit [1]); 0 for RPC candidates
   uint32_t SectorLogicCandData_v1::rpcBis78Coin() const {
      if (system() != TGC) return 0;
      return (coinType() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_COINTYPE_RPC_BIS78_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_COINTYPE_RPC_BIS78_MASK;
   }

   // Get the TGC-EIL4 flag of an endcap candidate (CoinType bit [2]); 0 for RPC candidates
   uint32_t SectorLogicCandData_v1::tgcEil4Coin() const {
      if (system() != TGC) return 0;
      return (coinType() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_COINTYPE_TGC_EIL4_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_COINTYPE_TGC_EIL4_MASK;
   }

   // Get the Tile coincidence flag (CoinType bit [3], same bit for barrel and endcap)
   uint32_t SectorLogicCandData_v1::tileCoin() const {
      return (coinType() >> LVL1::MUCTPIDataformat::SL_TO_MUCTPI_COINTYPE_TILE_SHIFT) & LVL1::MUCTPIDataformat::SL_TO_MUCTPI_COINTYPE_TILE_MASK;
   }

} // namespace xAOD
