/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/

#ifndef FLAVORTAGINFERENCE_INPUT_DEPENDENCY_H
#define FLAVORTAGINFERENCE_INPUT_DEPENDENCY_H

#include "AthenaBaseComps/AthReentrantAlgorithm.h"
#include "StoreGate/ReadHandleKey.h"
#include "StoreGate/ReadDecorHandleKey.h"

#include <set>
#include <string>
#include <vector>

namespace FlavorTagInference {
  /** Optional input container of a DecoratorAlg and the decorations read from it. */
  template <typename T>
  class InputDependency
  {
  public:
    InputDependency(AthReentrantAlgorithm* owner,
                    const std::string& property,
                    const std::string& doc);
    InputDependency(const InputDependency&) = delete;
    InputDependency& operator=(const InputDependency&) = delete;

    /** Declare the container and its decorations, skipping full names in @c veto. */
    StatusCode initialize(const std::set<std::string>& decorations,
                          const std::set<std::string>& veto);

  private:
    MsgStream& msg(MSG::Level lvl) const { return m_owner->msg(lvl); }
    bool msgLvl(MSG::Level lvl) const { return m_owner->msgLvl(lvl); }

    AthReentrantAlgorithm* m_owner;
    std::string m_property;
    SG::ReadHandleKey<T> m_key;
    std::vector<SG::ReadDecorHandleKey<T>> m_decorKeys;
  };

  template <typename T>
  InputDependency<T>::InputDependency(AthReentrantAlgorithm* owner,
                                      const std::string& property,
                                      const std::string& doc):
    m_owner(owner),
    m_property(property),
    m_key(owner, property, "", doc)
  {
  }

  template <typename T>
  StatusCode InputDependency<T>::initialize(
    const std::set<std::string>& decorations,
    const std::set<std::string>& veto)
  {
    ATH_CHECK(m_key.initialize(!m_key.empty()));
    if (!decorations.empty() && m_key.empty()) {
      ATH_MSG_ERROR("reading decorations without setting " << m_property);
      return StatusCode::FAILURE;
    }
    // handle keys aren't movable once declared as a property
    m_decorKeys.reserve(decorations.size());
    for (const std::string& key: decorations) {
      const std::string full = m_key.key() + "." + key;
      if (veto.count(full)) {
        ATH_MSG_DEBUG("Not declaring accessor: " + full);
        continue;
      }
      ATH_MSG_DEBUG("Adding accessor: " + full);
      m_decorKeys.emplace_back(m_owner, key, full, "");
      ATH_CHECK(m_decorKeys.back().initialize());
    }
    return StatusCode::SUCCESS;
  }
}

#endif
