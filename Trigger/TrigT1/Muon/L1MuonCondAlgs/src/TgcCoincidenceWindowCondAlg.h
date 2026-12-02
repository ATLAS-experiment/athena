/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef L1MUONCONDALGS_TGCCOINCIDENCEWINDOWCONDALG_H
#define L1MUONCONDALGS_TGCCOINCIDENCEWINDOWCONDALG_H

#include <string>

#include "AthenaBaseComps/AthCondAlgorithm.h"
#include "AthenaPoolUtilities/CondAttrListCollection.h"
#include "L1MuonCondData/TgcCoincidenceWindow.h"
#include "StoreGate/ReadCondHandleKey.h"
#include "StoreGate/WriteCondHandleKey.h"

namespace L1Muon::L1TGC {

/**
 * @brief Builds the TgcCoincidenceWindow, read either from
 * an external file (JSONFile) or from the "data" attribute of every channel of
 * a conditions DB folder (ReadKey).
 */
class TgcCoincidenceWindowCondAlg : public AthCondAlgorithm {
 public:
  using AthCondAlgorithm::AthCondAlgorithm;
  virtual ~TgcCoincidenceWindowCondAlg() = default;

  virtual StatusCode initialize() override;
  virtual StatusCode execute(const EventContext& ctx) const override;

 private:
  /// Parse one payload and add its coincidence windows to @p table.
  /// @p source names the payload (e.g. the local file) in messages.
  StatusCode addPayload(const std::string& payload, const std::string& source,
                        TgcCoincidenceWindow& table) const;

	SG::ReadCondHandleKey<CondAttrListCollection> m_readKey{
			this, "ReadKey", "",
			"Conditions database folder with the coincidence windows"};      
  SG::WriteCondHandleKey<TgcCoincidenceWindow> m_writeKey{
      this, "WriteKey", "TgcCoincidenceWindow",
      "Key of the output coincidence windows"};
  Gaudi::Property<std::string> m_jsonFile{
      this, "JSONFile", "",
      "Local JSON file with the coincidence windows, read if ReadKey is not set"};
};

}  // namespace L1Muon::L1TGC

#endif
