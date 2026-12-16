/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef L1CTCOMMON_MUCTPI_CONSTANTS_H
#define L1CTCOMMON_MUCTPI_CONSTANTS_H

#include <array>
#include <cstdint>
#include <utility>

// Phase-II MUCTPI constants that are not part of the input or readout data formats

namespace LVL1::MUCTPIConstants {

  // Number of muon sector processors (MSPs) on each side (A and C)
  static constexpr unsigned NUMBER_OF_MSPS_PER_SIDE = 2;
  static constexpr unsigned NUMBER_OF_MUON_SECTOR_PROCESSORS = 2 * NUMBER_OF_MSPS_PER_SIDE;

  // Number of sector logic boards per side (board IDs run from 0 to N-1 in phi, board 0 covers trigger sector 0)
  // RPC sectors 10 and 14 have two boards each, so there are 18 RPC boards for 16 sectors (see RPC_SL_BOARD_TO_SECTOR)
  static constexpr uint16_t NUMBER_OF_RPC_SL_BOARDS = 18;
  static constexpr uint16_t NUMBER_OF_TGC_SL_BOARDS = 24;

  // Number of links from each sector logic board to the MUCTPI (fiber IDs run from 0 to N-1)
  // This is the largest number for RPC, the boards of the split sectors have fewer (see RPC_SL_BOARD_NUMBER_OF_LINKS)
  static constexpr uint16_t NUMBER_OF_LINKS_PER_RPC_SL = 2;
  static constexpr uint16_t NUMBER_OF_LINKS_PER_TGC_SL = 3;
  static constexpr unsigned NUMBER_OF_CANDIDATES_PER_SL_LINK = 2;

  // Number of SL links per MSP (8 RPC sectors x 2 links + 12 TGC SLs x 3 links) and number of inputs to the MSP sorting
  static constexpr unsigned NUMBER_OF_SL_LINKS_PER_MSP = 52;
  static constexpr unsigned MSP_SORTING_NUMBER_OF_INPUTS = NUMBER_OF_SL_LINKS_PER_MSP * NUMBER_OF_CANDIDATES_PER_SL_LINK;

  // MSP sorting network for the output to Global:
  //   Stage 1: the 104 inputs are split into 4 groups of 26, each sorted and reduced to the 24 highest pT candidates
  //   Stage 2: pairs of 24 are merged by a 48-input network and reduced to 24
  //   Stage 3: the last two groups of 24 are merged by the same 48-input network into the 24 sent to Global
  static constexpr unsigned MSP_SORTING_NUMBER_OF_GROUPS = 4;
  static constexpr unsigned MSP_SORTING_GROUP_SIZE = MSP_SORTING_NUMBER_OF_INPUTS / MSP_SORTING_NUMBER_OF_GROUPS;
  static constexpr unsigned MSP_SORTING_NUMBER_OF_OUTPUTS = 24;
  static constexpr unsigned MSP_SORTING_MERGE_SIZE = 2 * MSP_SORTING_NUMBER_OF_OUTPUTS;

  // Pairs of inputs compared by the MSP sorting network, in hardware order
  // Each pair (a, b) is a compare-and-swap step that puts the candidate with the higher pT threshold at a
  // Group network of stage 1, sorting one group of 26 inputs (its first 24 outputs are kept)
  static constexpr std::array<std::pair<uint8_t, uint8_t>, 141> MSP_SORTING_GROUP_NETWORK = {{
    {0,1},{2,3},{4,5},{6,7},{8,9},{10,11},{12,13},{14,15},{16,17},{18,19},{20,21},{22,23},{24,25},
    {0,2},{1,3},{4,6},{5,7},{8,10},{9,11},{14,16},{15,17},{18,20},{19,21},{22,24},{23,25},
    {0,4},{1,5},{2,6},{3,7},{8,14},{9,16},{10,13},{11,17},{12,15},{18,22},{19,23},{20,24},{21,25},
    {0,18},{1,19},{2,20},{3,21},{4,22},{5,23},{6,24},{7,25},{8,12},{10,14},{11,15},{13,17},
    {1,18},{2,10},{3,20},{4,8},{5,22},{6,14},{7,24},{9,12},{11,19},{13,16},{15,23},{17,21},
    {0,4},{1,9},{3,13},{5,15},{6,18},{7,19},{8,11},{10,20},{12,22},{14,17},{16,24},{21,25},
    {2,4},{3,11},{5,9},{10,12},{13,15},{14,22},{16,20},{21,23},
    {1,4},{3,8},{6,10},{7,13},{9,11},{12,18},{14,16},{15,19},{17,22},{21,24},
    {1,2},{3,6},{4,5},{7,12},{8,10},{9,14},{11,16},{13,18},{15,17},{19,22},{20,21},{23,24},
    {2,3},{4,6},{5,10},{7,9},{11,13},{12,14},{15,20},{16,18},{19,21},{22,23},
    {3,4},{5,6},{7,8},{9,10},{11,12},{13,14},{15,16},{17,18},{19,20},{21,22},
    {5,7},{6,8},{9,11},{10,12},{13,15},{14,16},{17,19},{18,20},
    {4,5},{6,7},{8,9},{10,11},{12,13},{14,15},{16,17},{18,19},{20,21}
  }};

  // Merge network of stages 2 and 3, merging two sorted groups of 24 inputs (its first 24 outputs are kept)
  static constexpr std::array<std::pair<uint8_t, uint8_t>, 80> MSP_SORTING_MERGE_NETWORK = {{
    {0,24},{1,25},{2,26},{3,27},{4,28},{5,29},{6,30},{7,31},{8,32},{9,33},{10,34},{11,35},
    {12,36},{13,37},{14,38},{15,39},{16,40},{17,41},{18,42},{19,43},{20,44},{21,45},{22,46},{23,47},
    {16,24},{17,25},{18,26},{19,27},{20,28},{21,29},{22,30},{23,31},
    {8,16},{9,17},{10,18},{11,19},{12,20},{13,21},{14,22},{15,23},
    {24,32},{25,33},{26,34},{27,35},
    {4,8},{5,9},{6,10},{7,11},{12,16},{13,17},{14,18},{15,19},
    {20,24},{21,25},{22,26},{23,27},
    {2,4},{3,5},{6,8},{7,9},{10,12},{11,13},{14,16},{15,17},
    {18,20},{19,21},{22,24},{23,25},
    {1,2},{3,4},{5,6},{7,8},{9,10},{11,12},{13,14},{15,16},
    {17,18},{19,20},{21,22},{23,24}
  }};

  // Sector logic board to MSP mapping (the same for sides A and C)
  // Each MSP receives 52 SL links, numbered 0-51 in front-panel order
  // A TGC board sends 3 links and an RPC board 2 (1 for each board of the split sectors 10 and 14)
  // Boards plugged into the front-panel links of each MSP (each board's links are next to each other)
  //   Links  | MSP 0                 | MSP 1
  //   0-11   | TGC 7, 8, 9, 10       | TGC 6, 5, 4, 3
  //   12-19  | RPC 5, 6, 7, 8        | RPC 4, 3, 2, 1
  //   20-31  | TGC 11, 12, 13, 14    | TGC 2, 1, 0, 23
  //   32-39  | RPC 9, 10, 11, 12, 13 | RPC 0, 17, 16, 15, 14
  //   40-51  | TGC 15, 16, 17, 18    | TGC 22, 21, 20, 19
  // Each table below has one entry per board, in board number order (board 0 covers trigger sector 0)
  // TODO: Confirm the front-panel link positions of the split sector boards (10, 11, 15, 16)
  // *_SL_BOARD_TO_MSP: MSP (0 or 1) that processes the board
  // *_SL_BOARD_TO_MSP_FIRST_LINK: front-panel position (0-51) of the board's first link
  static constexpr uint8_t RPC_SL_BOARD_TO_MSP[NUMBER_OF_RPC_SL_BOARDS] = {
    1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1
  };
  static constexpr uint8_t TGC_SL_BOARD_TO_MSP[NUMBER_OF_TGC_SL_BOARDS] = {
    1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1
  };
  static constexpr uint8_t RPC_SL_BOARD_TO_MSP_FIRST_LINK[NUMBER_OF_RPC_SL_BOARDS] = {
    32, 18, 16, 14, 12, 12, 14, 16, 18, 32, 34, 35, 36, 38, 38, 37, 36, 34
  };
  // Number of links of the board that send candidates (fiber IDs run from 0 to N-1)
  static constexpr uint8_t RPC_SL_BOARD_NUMBER_OF_LINKS[NUMBER_OF_RPC_SL_BOARDS] = {
    2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 2, 2, 2, 1, 1, 2
  };
  // RPC trigger sector (0-15) of the board (sectors 10 and 14 have two boards each)
  static constexpr uint8_t RPC_SL_BOARD_TO_SECTOR[NUMBER_OF_RPC_SL_BOARDS] = {
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 11, 12, 13, 14, 14, 15
  };
  // Front-panel position (0-51) of the TGC board's first link
  static constexpr uint8_t TGC_SL_BOARD_TO_MSP_FIRST_LINK[NUMBER_OF_TGC_SL_BOARDS] = {
    26, 23, 20,  9,  6,  3,  0,  0,  3,  6,  9, 20, 23, 26, 29, 40, 43, 46, 49, 49, 46, 43, 40, 29
  };

  // Readout fibres per MSP: which SL links (by front-panel position 0-51) feed each fibre
  // Fibre 0: links 0-11,
  // Fibre 1: links 12-31,
  // Fibre 2: links 32-51
  static constexpr unsigned NUMBER_OF_READOUT_FIBRES_PER_MSP = 3;
  static constexpr uint8_t READOUT_FIBRE_FIRST_SL_LINK[NUMBER_OF_READOUT_FIBRES_PER_MSP] = {0, 12, 32};

  // Number of least significant bits of eta/phi ignored when comparing candidates for overlap removal
  static constexpr uint32_t OVERLAP_RPC_ETA_IGNORED_LSBS = 6;
  static constexpr uint32_t OVERLAP_TGC_ETA_IGNORED_LSBS = 5;
  static constexpr uint32_t OVERLAP_PHI_IGNORED_LSBS = 1;

} // namespace LVL1::MUCTPIConstants

#endif // L1CTCOMMON_MUCTPI_CONSTANTS_H
