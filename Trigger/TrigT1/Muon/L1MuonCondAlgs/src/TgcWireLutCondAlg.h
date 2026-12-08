/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef L1MUONCONDALGS_TGCWIRELUTCONDALG_H
#define L1MUONCONDALGS_TGCWIRELUTCONDALG_H

#include <string>

#include "AthenaBaseComps/AthCondAlgorithm.h"
#include "AthenaPoolUtilities/CondAttrListCollection.h"
#include "L1MuonCondData/TgcWireLut.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "StoreGate/WriteCondHandleKey.h"

namespace L1Muon::L1TGC {

/**
 * @brief Builds the TgcWireLut, read either from
 * an external file (JSONFile) or from the "data" attribute of every channel of
 * a conditions DB folder (ReadKey).
 */
class TgcWireLutCondAlg : public AthCondAlgorithm {
 public:
  using AthCondAlgorithm::AthCondAlgorithm;
  virtual ~TgcWireLutCondAlg() = default;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

 private:
  /// Parse one payload and add its entries to @p table.
  /// @p source names the payload (e.g. the local file) in messages.
  StatusCode addPayload(const std::string& payload, const std::string& source,
                        TgcWireLut& table) const;

  SG::ReadCondHandleKey<CondAttrListCollection> m_readKey{
      this, "ReadKey", "", "Conditions database folder with the Wire LUT"};
  SG::WriteCondHandleKey<TgcWireLut> m_writeKey{this, "WriteKey", "TgcWireLut",
                                                "Key of the output Wire LUT"};
  Gaudi::Property<std::string> m_jsonFile{
      this, "JSONFile", "",
      "Local JSON file with the Wire LUT, read if ReadKey is not set"};
};

}  // namespace L1Muon::L1TGC

#endif
