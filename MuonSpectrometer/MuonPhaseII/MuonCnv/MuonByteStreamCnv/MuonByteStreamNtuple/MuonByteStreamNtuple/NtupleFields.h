/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef MUONBYTESTREAMNTUPLE_NTUPLEFIELDS_H
#define MUONBYTESTREAMNTUPLE_NTUPLEFIELDS_H

/**
 * @file NtupleFields.h
 * @brief Common RNTuple fields for the dumper applications (event header, ROB headers, decoding errors)
 *
 * Shared by the dumper applications of all the systems (muon_bs_dump, nsw_vmm_dump, ...), which
 * add their own system-specific field groups next to these. Header-only, in its own package so
 * that the decoder/encoder libraries stay ROOT-free (online / cppyy use): only the applications
 * link ROOT (ROOTNTuple).
 *
 * Usage: create the field groups on a model, create the writer, then per event clear(), add(...)
 * and fill() the groups before RNTupleWriter::Fill():
 * @code
 *   auto model = ROOT::RNTupleModel::Create();
 *   ntuple::EventFields event(*model);
 *   ntuple::ErrorFields errors(*model);
 *   auto writer = ROOT::RNTupleWriter::Recreate(std::move(model), "MuonBS", fileName);
 *   ...
 *   event.fill(fullEvent); errors.clear(); errors.add(decoder.sourceId(), decoder.errors()); writer->Fill();
 * @endcode
 * The field pointers stay valid as long as the writer (which owns the model) is alive.
 */

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <ROOT/RNTupleModel.hxx>

#include "eformat/eformat.h"

#include "MuonCommonByteStream/DecodeError.h"

namespace MuonR4::bs::ntuple {

  /// @brief Event header fields, one value per event
  class EventFields {
   public:
    explicit EventFields(ROOT::RNTupleModel& model)
        : m_runNumber(model.MakeField<uint32_t>("runNumber")),
          m_lumiBlock(model.MakeField<uint32_t>("lumiBlock")),
          m_globalId(model.MakeField<uint64_t>("globalId")),
          m_l1Id(model.MakeField<uint32_t>("l1Id")),
          m_bcId(model.MakeField<uint32_t>("bcId")),
          m_l1TriggerType(model.MakeField<uint32_t>("l1TriggerType")),
          m_timeSeconds(model.MakeField<uint32_t>("timeSeconds")),
          m_timeNanoseconds(model.MakeField<uint32_t>("timeNanoseconds")) {}

    void fill(const eformat::read::FullEventFragment& event) {
      *m_runNumber = event.run_no();
      *m_lumiBlock = event.lumi_block();
      *m_globalId = event.global_id();
      *m_l1Id = event.lvl1_id();
      *m_bcId = event.bc_id();
      *m_l1TriggerType = event.lvl1_trigger_type();
      *m_timeSeconds = event.bc_time_seconds();
      *m_timeNanoseconds = event.bc_time_nanoseconds();
    }

   private:
    std::shared_ptr<uint32_t> m_runNumber;
    std::shared_ptr<uint32_t> m_lumiBlock;
    std::shared_ptr<uint64_t> m_globalId;
    std::shared_ptr<uint32_t> m_l1Id;
    std::shared_ptr<uint32_t> m_bcId;
    std::shared_ptr<uint32_t> m_l1TriggerType;
    std::shared_ptr<uint32_t> m_timeSeconds;
    std::shared_ptr<uint32_t> m_timeNanoseconds;
  };

  /**
   * @brief ROB and ROD header fields, one entry per ROB in the event (all vectors have the same size)
   *
   * eformat wraps each ROD fragment (written by the readout, here the swROD) in a ROB fragment
   * (added by the dataflow): both have a source id, a version and status words, which are
   * stored separately (rob* and rod* fields). The ROD fields are 0 / empty if the ROD part
   * fails the eformat check.
   */
  class RobFields {
   public:
    /// @param withData also store the raw ROD data words (rodData, a vector per ROB)
    explicit RobFields(ROOT::RNTupleModel& model, const bool withData = false)
        : m_robSourceId(model.MakeField<std::vector<uint32_t>>("robSourceId")),
          m_robSubdetector(model.MakeField<std::vector<uint8_t>>("robSubdetector")),
          m_robModuleId(model.MakeField<std::vector<uint16_t>>("robModuleId")),
          m_robVersion(model.MakeField<std::vector<uint32_t>>("robVersion")),
          m_robStatus(model.MakeField<std::vector<std::vector<uint32_t>>>("robStatus")),
          m_robChecksumType(model.MakeField<std::vector<uint8_t>>("robChecksumType")),
          m_robChecksumOk(model.MakeField<std::vector<bool>>("robChecksumOk")),
          m_robCheckOk(model.MakeField<std::vector<bool>>("robCheckOk")),
          m_rodCheckOk(model.MakeField<std::vector<bool>>("rodCheckOk")),
          m_rodSourceId(model.MakeField<std::vector<uint32_t>>("rodSourceId")),
          m_rodVersion(model.MakeField<std::vector<uint32_t>>("rodVersion")),
          m_rodRunNumber(model.MakeField<std::vector<uint32_t>>("rodRunNumber")),
          m_rodL1Id(model.MakeField<std::vector<uint32_t>>("rodL1Id")),
          m_rodBcId(model.MakeField<std::vector<uint16_t>>("rodBcId")),
          m_rodL1TriggerType(model.MakeField<std::vector<uint32_t>>("rodL1TriggerType")),
          m_rodDetEvType(model.MakeField<std::vector<uint32_t>>("rodDetEvType")),
          m_rodStatus(model.MakeField<std::vector<std::vector<uint32_t>>>("rodStatus")),
          m_rodNData(model.MakeField<std::vector<uint32_t>>("rodNData")) {
      if (withData) m_rodData = model.MakeField<std::vector<std::vector<uint32_t>>>("rodData");
    }

    void clear() {
      m_robSourceId->clear();
      m_robSubdetector->clear();
      m_robModuleId->clear();
      m_robVersion->clear();
      m_robStatus->clear();
      m_robChecksumType->clear();
      m_robChecksumOk->clear();
      m_robCheckOk->clear();
      m_rodCheckOk->clear();
      m_rodSourceId->clear();
      m_rodVersion->clear();
      m_rodRunNumber->clear();
      m_rodL1Id->clear();
      m_rodBcId->clear();
      m_rodL1TriggerType->clear();
      m_rodDetEvType->clear();
      m_rodStatus->clear();
      m_rodNData->clear();
      if (m_rodData) m_rodData->clear();
    }

    /// @param subdetector as from ByteStreamFileLoop::subdetector (with the fix for early NSW data)
    void add(const eformat::read::ROBFragment& rob, const uint8_t subdetector) {
      // ROB header
      const bool robOk = rob.check_rob_noex();
      const eformat::helper::SourceIdentifier sid(rob.rob_source_id());
      m_robSourceId->push_back(rob.rob_source_id());
      m_robSubdetector->push_back(subdetector);
      m_robModuleId->push_back(sid.module_id());
      m_robVersion->push_back(rob.version());
      m_robStatus->emplace_back(rob.status(), rob.status() + rob.nstatus());
      m_robChecksumType->push_back(static_cast<uint8_t>(rob.checksum_type()));
      m_robChecksumOk->push_back(robOk && rob.checksum());  // true also if there is no checksum
      m_robCheckOk->push_back(robOk);

      // ROD header and data: meaningless if the ROD part is corrupted
      const bool rodOk = robOk && rob.check_rod_noex();
      m_rodCheckOk->push_back(rodOk);
      m_rodSourceId->push_back(rodOk ? rob.rod_source_id() : 0);
      m_rodVersion->push_back(rodOk ? rob.rod_version() : 0);
      m_rodRunNumber->push_back(rodOk ? rob.rod_run_no() : 0);
      m_rodL1Id->push_back(rodOk ? rob.rod_lvl1_id() : 0);
      m_rodBcId->push_back(rodOk ? rob.rod_bc_id() : 0);
      m_rodL1TriggerType->push_back(rodOk ? rob.rod_lvl1_trigger_type() : 0);
      m_rodDetEvType->push_back(rodOk ? rob.rod_detev_type() : 0);
      std::vector<uint32_t>& rodStatus = m_rodStatus->emplace_back();
      if (rodOk) rodStatus.assign(rob.rod_status(), rob.rod_status() + rob.rod_nstatus());
      m_rodNData->push_back(rodOk ? rob.rod_ndata() : 0);
      if (m_rodData) {
        std::vector<uint32_t>& data = m_rodData->emplace_back();
        if (rodOk) data.assign(rob.rod_data(), rob.rod_data() + rob.rod_ndata());
      }
    }

   private:
    // ROB header
    std::shared_ptr<std::vector<uint32_t>> m_robSourceId;
    std::shared_ptr<std::vector<uint8_t>> m_robSubdetector;
    std::shared_ptr<std::vector<uint16_t>> m_robModuleId;
    std::shared_ptr<std::vector<uint32_t>> m_robVersion;
    std::shared_ptr<std::vector<std::vector<uint32_t>>> m_robStatus;  ///< all ROB status words
    std::shared_ptr<std::vector<uint8_t>> m_robChecksumType;          ///< eformat::CheckSum (0 = none)
    std::shared_ptr<std::vector<bool>> m_robChecksumOk;
    std::shared_ptr<std::vector<bool>> m_robCheckOk;  ///< eformat check of the ROB header
    // ROD header and data
    std::shared_ptr<std::vector<bool>> m_rodCheckOk;  ///< eformat check of the ROD fragment
    std::shared_ptr<std::vector<uint32_t>> m_rodSourceId;
    std::shared_ptr<std::vector<uint32_t>> m_rodVersion;
    std::shared_ptr<std::vector<uint32_t>> m_rodRunNumber;
    std::shared_ptr<std::vector<uint32_t>> m_rodL1Id;
    std::shared_ptr<std::vector<uint16_t>> m_rodBcId;
    std::shared_ptr<std::vector<uint32_t>> m_rodL1TriggerType;
    std::shared_ptr<std::vector<uint32_t>> m_rodDetEvType;
    std::shared_ptr<std::vector<std::vector<uint32_t>>> m_rodStatus;  ///< all ROD status words
    std::shared_ptr<std::vector<uint32_t>> m_rodNData;
    std::shared_ptr<std::vector<std::vector<uint32_t>>> m_rodData;  ///< only if requested
  };

  /// @brief Decoding errors and warnings of the event, one entry per DecodeError (all vectors have the same size)
  class ErrorFields {
   public:
    explicit ErrorFields(ROOT::RNTupleModel& model)
        : m_robSourceId(model.MakeField<std::vector<uint32_t>>("errorRobSourceId")),
          m_category(model.MakeField<std::vector<std::string>>("errorCategory")),
          m_code(model.MakeField<std::vector<int32_t>>("errorCode")),
          m_isWarning(model.MakeField<std::vector<bool>>("errorIsWarning")),
          m_wordOffset(model.MakeField<std::vector<uint32_t>>("errorWordOffset")) {}

    void clear() {
      m_robSourceId->clear();
      m_category->clear();
      m_code->clear();
      m_isWarning->clear();
      m_wordOffset->clear();
    }

    /// add the errors recorded by a decoder (RobDecoderBase::errors()) for ROB @p robSourceId
    void add(const uint32_t robSourceId, const std::vector<DecodeError>& errors) {
      for (const DecodeError& e : errors) {
        m_robSourceId->push_back(robSourceId);
        m_category->emplace_back(e.code.category().name());
        m_code->push_back(e.code.value());
        m_isWarning->push_back(e.severity == Severity::Warning);
        m_wordOffset->push_back(static_cast<uint32_t>(e.wordOffset));
      }
    }

   private:
    std::shared_ptr<std::vector<uint32_t>> m_robSourceId;
    std::shared_ptr<std::vector<std::string>> m_category;  ///< std::error_category name, e.g. "MuonCommon", "MuonNSW"
    std::shared_ptr<std::vector<int32_t>> m_code;          ///< value of the error enum of the category
    std::shared_ptr<std::vector<bool>> m_isWarning;
    std::shared_ptr<std::vector<uint32_t>> m_wordOffset;
  };

}  // namespace MuonR4::bs::ntuple

#endif  // MUONBYTESTREAMNTUPLE_NTUPLEFIELDS_H
