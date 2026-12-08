/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef INDETEVENTATHENAPOOL_RDOCOMPAREALG_H
#define INDETEVENTATHENAPOOL_RDOCOMPAREALG_H

/**
 * @file RdoCompareAlg.h
 * @brief Check whether RDO container after T/P roundtrip holds the same data.
 */

#include <AthenaBaseComps/AthReentrantAlgorithm.h>
#include <InDetRawData/PixelRDO_Container.h>
#include <InDetRawData/SCT_RDO_Container.h>
#include <StoreGate/ReadHandle.h>
#include <StoreGate/ReadHandleKey.h>

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace InDetRdoCnv {

/// @brief Fails the job if two RDO containers differ in any word.
template <class TRANS>
class RdoCompareAlg : public AthReentrantAlgorithm {
public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  virtual StatusCode initialize() override {
    ATH_CHECK(m_leftKey.initialize());
    ATH_CHECK(m_rightKey.initialize());

    return StatusCode::SUCCESS;
  }

  virtual StatusCode execute(const EventContext& ctx) const override {
    SG::ReadHandle<TRANS> left(m_leftKey, ctx);
    SG::ReadHandle<TRANS> right(m_rightKey, ctx);
    ATH_CHECK(left.isValid());
    ATH_CHECK(right.isValid());

    const Contents leftContents = contentsOf(*left);
    const Contents rightContents = contentsOf(*right);

    if (leftContents != rightContents) {
      ATH_MSG_ERROR("'{}' and '{}' differ: {}", m_leftKey.key(), m_rightKey.key(),
                    describe(leftContents, rightContents));
      return StatusCode::FAILURE;
    }

    size_t words = 0;
    for (const auto& [hash, rdos] : leftContents) {
      words += rdos.size();
    }

    ATH_MSG_INFO("'{}' and '{}' agree: {} collection(s), {} RDO(s)", m_leftKey.key(), m_rightKey.key(),
                 leftContents.size(), words);

    return StatusCode::SUCCESS;
  }

private:
  /// (identifier, raw data word) for every RDO, by collection hash.
  using Rdos = std::vector<std::pair<Identifier, unsigned int>>;
  using Contents = std::map<IdentifierHash, Rdos>;

  static Contents contentsOf(const TRANS& container) {
    Contents contents;

    for (const auto* collection : container) {
      if (collection == nullptr) {
        continue;
      }

      Rdos& rdos = contents[collection->identifyHash()];
      rdos.reserve(collection->size());
      for (const auto* rdo : *collection) {
        rdos.emplace_back(rdo->identify(), rdo->getWord());
      }
    }
    return contents;
  }

  static std::string describe(const Contents& left, const Contents& right) {
    if (left.size() != right.size()) {
      return std::format("{} vs {} collection(s)", left.size(), right.size());
    }

    for (const auto& [hash, rdos] : left) {
      const auto found = right.find(hash);
      if (found == right.end()) {
        return std::format("collection {} is missing", static_cast<unsigned int>(hash));
      }

      if (found->second != rdos) {
        if (found->second.size() != rdos.size()) {
          return std::format("collection {} holds {} RDO(s) on one side and {} on the other",
                             static_cast<unsigned int>(hash), rdos.size(), found->second.size());
        }

        return std::format("collection {} holds {} RDO(s) on both sides, but with different contents",
                           static_cast<unsigned int>(hash), rdos.size());
      }
    }

    return "unknown reason";
  }

  SG::ReadHandleKey<TRANS> m_leftKey{this, "Left", "", "One container"};
  SG::ReadHandleKey<TRANS> m_rightKey{this, "Right", "", "The other"};
};

/// @name The instantiations:
/// @{
class PixelRdoCompareAlg : public RdoCompareAlg<PixelRDO_Container> {
public:
  using RdoCompareAlg::RdoCompareAlg;
};

class StripRdoCompareAlg : public RdoCompareAlg<SCT_RDO_Container> {
public:
  using RdoCompareAlg::RdoCompareAlg;
};
/// @}

}  // namespace InDetRdoCnv

#endif  // INDETEVENTATHENAPOOL_RDOCOMPAREALG_H
