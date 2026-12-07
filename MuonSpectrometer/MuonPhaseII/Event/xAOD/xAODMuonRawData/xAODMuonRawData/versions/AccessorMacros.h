/*
   Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef XAODMUONRAWDATA_VERSIONS_ACCESSORMACROS_H
#define XAODMUONRAWDATA_VERSIONS_ACCESSORMACROS_H

#include <string>
#include <string_view>

/**
 * Helpers to implement the xAOD muon RDO classes. Only to be included in the source files.
 *
 * Every aux variable is named <prefix><variable>:
 *  - the variables of the common base classes (MuonRDO_v1) use s_commonPrefix, so that they have the
 *    same name and type in every technology container (they can be accessed through a base-class view)
 *  - the technology specific variables use the technology prefix (e.g. "MmRdo_"), so that the same
 *    name (e.g. channel) can have different types in different technologies
 */
namespace xAOD::MuonRawDataDetail {
  inline constexpr std::string_view s_commonPrefix{"MuonRdo_"};
  inline constexpr std::string_view s_mmPrefix{"MmRdo_"};
  inline constexpr std::string_view s_stgcPrefix{"sTgcRdo_"};
  inline constexpr std::string_view s_robHeaderPrefix{"MuonRob_"};
}  // namespace xAOD::MuonRawDataDetail

/// Scalar getter and setter of a variable named PREFIX + GETTER
#define MUONRDO_IMPLEMENT_SETTER_GETTER(CLASS_NAME, PREFIX, DTYPE, GETTER, SETTER)  \
  DTYPE CLASS_NAME::GETTER() const {                                                \
    static const SG::ConstAccessor<DTYPE> acc{std::string{PREFIX} + #GETTER};       \
    return acc(*this);                                                              \
  }                                                                                 \
  void CLASS_NAME::SETTER(DTYPE value) {                                            \
    static const SG::Accessor<DTYPE> acc{std::string{PREFIX} + #GETTER};            \
    acc(*this) = value;                                                             \
  }

/// Registration of the aux variable VAR (data member of the aux container) as PREFIX + VAR
#define MUONRDO_AUXVARIABLE(PREFIX, VAR)                                \
  do {                                                                  \
    static const std::string varName = std::string{PREFIX} + #VAR;     \
    static const auxid_t auxid = getAuxID(varName, VAR);                \
    regAuxVar(auxid, varName, VAR);                                     \
  } while (false)

/// Registration of the aux variables of xAOD::MuonRDO_v1: to be called by every RDO aux container
#define MUONRDO_COMMON_AUXVARIABLES()                                   \
  MUONRDO_AUXVARIABLE(MuonRawDataDetail::s_commonPrefix, identifierHash);\
  MUONRDO_AUXVARIABLE(MuonRawDataDetail::s_commonPrefix, status)

#endif  // XAODMUONRAWDATA_VERSIONS_ACCESSORMACROS_H
