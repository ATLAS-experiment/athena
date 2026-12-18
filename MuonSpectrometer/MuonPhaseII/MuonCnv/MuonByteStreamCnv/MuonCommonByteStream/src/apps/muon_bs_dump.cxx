/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

/**
 * @file muon_bs_dump.cxx
 * @brief Generic dumper of muon ROB fragments from RAW bytestream files.
 *
 * It only relies on the common decoder package: it prints event and ROB headers
 * and optionally the raw ROD data words. With -o it also writes them to a ROOT RNTuple
 * (one entry per event, see MuonByteStreamNtuple/NtupleFields.h). It is meant as the template for the
 * system-specific dumpers.
 * Only the applications use ROOT: the decoder libraries never depend on it.
 */

#include <cstdlib>
#include <exception>
#include <iomanip>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "eformat/eformat.h"

#include "MuonCommonByteStream/ByteStreamFileLoop.h"
#include "MuonByteStreamNtuple/NtupleFields.h"

#include <ROOT/RNTupleModel.hxx>
#include <ROOT/RNTupleWriter.hxx>

namespace ntuple = MuonR4::bs::ntuple;

namespace {

  struct Params {
    bool printRaw{false};
    bool quiet{false};
    unsigned int verbosity{0};
    std::string outputFile;
    MuonR4::bs::LoopConfig loop;
    std::vector<std::string> fileNames;
  };

  void help(const char* progname) {
    std::cout << "Usage: " << progname << " [-v] [-r] [-a] [-q] [-o out.root] [-d <subdet>] [-n events] [-h] file1 file2 ..."
              << std::endl;
    std::cout << "\t[-n events]   maximum number of events to read (default = all)" << std::endl;
    std::cout << "\t[-d <subdet>] select a subdetector: MDT, RPC, TGC, CSC, MMG, STG or an id (e.g. 0x6b); repeatable" << std::endl;
    std::cout << "\t[-a]          dump all ROBs, not only muon ones" << std::endl;
    std::cout << "\t[-r]          include the raw ROD data words: printed (unless -q) and, with -o, stored in the RNTuple" << std::endl;
    std::cout << "\t[-o out.root] write event and ROB headers to the RNTuple 'MuonBS' in out.root" << std::endl;
    std::cout << "\t[-q]          no event and ROB printout (e.g. with -o)" << std::endl;
    std::cout << "\tMultiple [-v] options increase printout detail level" << std::endl;
  }

  /// @return -1 on error, 0 to continue, 1 to exit successfully (help)
  int parseOptions(int argc, char** argv, Params& params) {
    for (int i = 1; i < argc; ++i) {
      const std::string arg{argv[i]};
      if (arg.size() < 2 || arg[0] != '-') {
        params.fileNames.push_back(arg);
        continue;
      }
      const bool hasValue = i + 1 < argc;
      switch (arg[1]) {
        case 'v': ++params.verbosity; break;
        case 'r': params.printRaw = true; break;
        case 'a': params.loop.allSubdetectors = true; break;
        case 'q': params.quiet = true; break;
        case 'o':
          if (!hasValue) { help(argv[0]); return -1; }
          params.outputFile = argv[++i];
          break;
        case 'n':
          if (!hasValue) { help(argv[0]); return -1; }
          params.loop.maxEvents = static_cast<unsigned int>(std::strtoul(argv[++i], nullptr, 10));
          break;
        case 'd': {
          if (!hasValue) { help(argv[0]); return -1; }
          const std::vector<uint8_t> ids = MuonR4::bs::ByteStreamFileLoop::subdetectorsFor(argv[++i]);
          params.loop.subdetectors.insert(params.loop.subdetectors.end(), ids.begin(), ids.end());
          break;
        }
        case 'h': help(argv[0]); return 1;
        default: help(argv[0]); return -1;
      }
    }
    if (params.fileNames.empty()) {
      help(argv[0]);
      return -1;
    }
    return 0;
  }

  void printWords(const uint32_t* words, const uint32_t n) {
    std::cout << std::hex << std::setfill('0');
    for (uint32_t i = 0; i < n; ++i) std::cout << " 0x" << std::setw(8) << words[i];
    std::cout << std::dec << std::setfill(' ');
  }

  void dumpRob(const eformat::read::ROBFragment& rob, const Params& params) {
    const uint8_t subdet = MuonR4::bs::ByteStreamFileLoop::subdetector(rob);
    const eformat::helper::SourceIdentifier sid(rob.rob_source_id());
    const bool robOk = rob.check_rob_noex();
    const bool rodOk = robOk && rob.check_rod_noex();

    // ROB header (added by the dataflow)
    std::cout << "  ROB 0x" << std::hex << std::setw(8) << std::setfill('0') << rob.rob_source_id() << std::dec << std::setfill(' ')
              << " (" << sid.human_detector() << ", subdet 0x" << std::hex << static_cast<unsigned int>(subdet) << std::dec
              << ", module " << sid.module_id() << ") status";
    printWords(rob.status(), rob.nstatus());
    std::cout << (robOk ? "" : " ROB CHECK FAILED") << std::endl;

    // ROD header (written by the readout)
    if (!rodOk) {
      std::cout << "    ROD CHECK FAILED" << std::endl;
      return;
    }
    std::cout << "    ROD 0x" << std::hex << std::setw(8) << std::setfill('0') << rob.rod_source_id() << std::dec << std::setfill(' ')
              << " L1ID " << rob.rod_lvl1_id() << " BCID " << rob.rod_bc_id() << " ndata " << rob.rod_ndata() << " status";
    printWords(rob.rod_status(), rob.rod_nstatus());
    std::cout << std::endl;

    if (params.verbosity > 1) {
      std::cout << "\tROB format version         0x" << std::hex << rob.version() << std::dec << std::endl;
      std::cout << "\tROB fragment size (words)  " << rob.fragment_size_word() << std::endl;
      std::cout << "\tROB checksum type          " << rob.checksum_type() << (rob.checksum() ? " (OK)" : " (MISMATCH)") << std::endl;
      std::cout << "\tROD format version         0x" << std::hex << rob.rod_version() << std::dec << std::endl;
      std::cout << "\tROD fragment size (words)  " << rob.rod_fragment_size_word() << std::endl;
      std::cout << "\tROD header size (words)    " << rob.rod_header_size_word() << std::endl;
      std::cout << "\tROD trailer size (words)   " << rob.rod_trailer_size_word() << std::endl;
      std::cout << "\tROD trigger type           " << rob.rod_lvl1_trigger_type() << std::endl;
      std::cout << "\tROD run number             " << rob.rod_run_no() << std::endl;
      std::cout << "\tROD detector event type    " << rob.rod_detev_type() << std::endl;
      std::cout << "\tROD status position        " << (rob.rod_status_position() == 0 ? "before data" : "after data") << std::endl;
    }

    if (params.printRaw) {
      const uint32_t* data = rob.rod_data();
      std::cout << std::hex << std::setfill('0');
      for (uint32_t i = 0; i < rob.rod_ndata(); ++i) {
        std::cout << "\t" << std::setw(8) << data[i];
        if (i % 4 == 3) std::cout << std::endl;
      }
      if (rob.rod_ndata() % 4 != 0) std::cout << std::endl;
      std::cout << std::dec << std::setfill(' ');
    }
  }

}  // namespace

int main(int argc, char** argv) {
  Params params;
  try {
    if (const int ret = parseOptions(argc, argv, params); ret != 0) return ret < 0 ? EXIT_FAILURE : EXIT_SUCCESS;
  } catch (const std::exception& e) {
    std::cerr << "Error parsing options: " << e.what() << std::endl;
    return EXIT_FAILURE;
  }

  MuonR4::bs::ByteStreamFileLoop loop(params.loop);

  if (!params.quiet) {
    loop.onEvent([&params](const eformat::read::FullEventFragment& event) {
      std::cout << "Event: run " << event.run_no() << " global ID " << event.global_id() << " L1ID " << event.lvl1_id()
                << " BCID " << event.bc_id() << std::endl;
      if (params.verbosity > 0) std::cout << "  number of ROBs " << event.nchildren() << std::endl;
    });
  }

  // The writer owns the model, the field groups share the field values with it. The RNTuple is
  // committed when the writer is destroyed (end of main, also after a read error).
  std::unique_ptr<ntuple::EventFields> eventFields;
  std::unique_ptr<ntuple::RobFields> robFields;
  std::unique_ptr<ROOT::RNTupleWriter> writer;
  if (!params.outputFile.empty()) {
    try {
      auto model = ROOT::RNTupleModel::Create();
      eventFields = std::make_unique<ntuple::EventFields>(*model);
      robFields = std::make_unique<ntuple::RobFields>(*model, params.printRaw);
      writer = ROOT::RNTupleWriter::Recreate(std::move(model), "MuonBS", params.outputFile);
    } catch (const std::exception& e) {
      std::cerr << "Cannot create the output RNTuple in " << params.outputFile << ": " << e.what() << std::endl;
      return EXIT_FAILURE;
    }
  }

  loop.onRob([&](const eformat::read::FullEventFragment&, const eformat::read::ROBFragment& rob) {
    if (!params.quiet) dumpRob(rob, params);
    if (writer) robFields->add(rob, MuonR4::bs::ByteStreamFileLoop::subdetector(rob));
  });

  if (writer) {
    loop.onEndEvent([&](const eformat::read::FullEventFragment& event) {
      eventFields->fill(event);
      writer->Fill();
      robFields->clear();
    });
  }

  try {
    const unsigned int nEvents = loop.run(params.fileNames);
    std::cout << "Processed events: " << nEvents << std::endl;
  } catch (const std::exception& e) {
    std::cerr << "Error: " << e.what() << std::endl;
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
