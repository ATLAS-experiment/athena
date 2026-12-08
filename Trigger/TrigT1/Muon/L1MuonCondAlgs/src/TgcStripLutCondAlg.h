/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef L1MUONCONDALGS_TGCSTRIPLUTCONDALG_H
#define L1MUONCONDALGS_TGCSTRIPLUTCONDALG_H

#include <string>

#include "AthenaBaseComps/AthCondAlgorithm.h"
#include "AthenaPoolUtilities/CondAttrListCollection.h"
#include "L1MuonCondData/TgcStripLut.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "StoreGate/WriteCondHandleKey.h"

namespace L1Muon::L1TGC {

/**
 * @brief Builds the TgcStripLut, read either from
 * an external file (JSONFile) or from the "data" attribute of every channel of
 * a conditions DB folder (ReadKey).
 */
class TgcStripLutCondAlg : public AthCondAlgorithm {
 public:
  using AthCondAlgorithm::AthCondAlgorithm;
  virtual ~TgcStripLutCondAlg() = default;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

 private:
  /// Parse one payload and add its entries to @p table.
  /// @p source names the payload (e.g. the local file) in messages.
  StatusCode addPayload(const std::string& payload, const std::string& source,
                        TgcStripLut& table) const;

  SG::ReadCondHandleKey<CondAttrListCollection> m_readKey{
      this, "ReadKey", "", "Conditions database folder with the Strip LUT"};
  SG::WriteCondHandleKey<TgcStripLut> m_writeKey{
      this, "WriteKey", "TgcStripLut", "Key of the output Strip LUT"};
  Gaudi::Property<std::string> m_jsonFile{
      this, "JSONFile", "",
      "Local JSON file with the Strip LUT, read if ReadKey is not set"};
};

}  // namespace L1Muon::L1TGC

#endif
