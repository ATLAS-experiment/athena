/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef INDETEVENTATHENAPOOL_RDOPERSISTENTALGS_H
#define INDETEVENTATHENAPOOL_RDOPERSISTENTALGS_H

/**
 * @file RdoPersistentAlgs.h
 * @brief Move an InDet RDO container between its transient and  persistent forms.
 */

#include <AthenaBaseComps/AthReentrantAlgorithm.h>
#include <InDetEventAthenaPool/InDetRawDataContainer_p2.h>
#include <InDetEventAthenaPool/SCT_RawDataContainer_p4.h>
#include <InDetIdentifier/PixelID.h>
#include <InDetIdentifier/SCT_ID.h>
#include <InDetRawData/PixelRDO_Container.h>
#include <InDetRawData/SCT1_RawData.h>
#include <InDetRawData/SCT3_RawData.h>
#include <InDetRawData/SCT_RDO_Container.h>
#include <StoreGate/ReadHandle.h>
#include <StoreGate/ReadHandleKey.h>
#include <StoreGate/WriteHandle.h>
#include <StoreGate/WriteHandleKey.h>

#include <memory>
#include <string>

#include "Pixel1RawDataContainerCnv_p2.h"
#include "SCT_RawDataContainerCnv_p4.h"

namespace InDetRdoCnv {

/// Identifier helper
template <class ID>
struct IdHelperTraits;

template <>
struct IdHelperTraits<PixelID> {
  static constexpr const char* storeKey = "PixelID";
};

template <>
struct IdHelperTraits<SCT_ID> {
  static constexpr const char* storeKey = "SCT_ID";
};

/// Setup helper
template <class CNV, class TRANS>
struct ConverterSetup {
  static StatusCode forWrite(CNV&, const TRANS&, MsgStream&) { return StatusCode::SUCCESS; }
};

/// For ITk Strip transToPers, figure out the RDO type.
template <>
struct ConverterSetup<SCT_RawDataContainerCnv_p4, SCT_RDO_Container> {
  static StatusCode forWrite(SCT_RawDataContainerCnv_p4& converter, const SCT_RDO_Container& container,
                             MsgStream& log) {
    for (const auto* collection : container) {
      if (collection == nullptr || collection->empty()) {
        continue;
      }

      const SCT_RDORawData* first = (*collection)[0];
      if (dynamic_cast<const SCT1_RawData*>(first) != nullptr) {
        converter.setType(1);
        return StatusCode::SUCCESS;
      }

      if (dynamic_cast<const SCT3_RawData*>(first) != nullptr) {
        converter.setType(3);
        return StatusCode::SUCCESS;
      }

      log << MSG::ERROR
          << "Strip RDOs are of a concrete type SCT_RawDataContainerCnv_p4 "
             "cannot write"
          << endmsg;
      return StatusCode::FAILURE;
    }

    converter.setType(1);
    return StatusCode::SUCCESS;
  }
};

/**
 * @brief Convert an RDO container to the persistent class that can be streamed.
 *
 * @tparam TRANS the transient container, e.g. @c PixelRDO_Container
 * @tparam PERS  its persistent form, e.g. @c InDetRawDataContainer_p2
 * @tparam CNV   the T/P converter between them
 * @tparam ID    the identifier helper the converter needs
 */
template <class TRANS, class PERS, class CNV, class ID>
class RdoToPersistentAlg : public AthReentrantAlgorithm {
public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  virtual StatusCode initialize() override {
    ATH_CHECK(detStore()->retrieve(m_idHelper, m_idHelperKey.value()));
    ATH_CHECK(m_transKey.initialize());
    ATH_CHECK(m_persKey.initialize());

    return StatusCode::SUCCESS;
  }

  virtual StatusCode execute(const EventContext& ctx) const override {
    SG::ReadHandle<TRANS> transient(m_transKey, ctx);
    ATH_CHECK(transient.isValid());

    auto persistent = std::make_unique<PERS>();

    CNV converter;
    converter.initialize(m_idHelper);
    using Setup = ConverterSetup<CNV, TRANS>;
    ATH_CHECK(Setup::forWrite(converter, *transient, msg()));
    converter.transToPers(transient.cptr(), persistent.get(), msg());

    SG::WriteHandle<PERS> handle(m_persKey, ctx);
    ATH_CHECK(handle.record(std::move(persistent)));

    return StatusCode::SUCCESS;
  }

private:
  SG::ReadHandleKey<TRANS> m_transKey{this, "Transient", "", "RDO container to convert"};
  SG::WriteHandleKey<PERS> m_persKey{this, "Persistent", "", "Streamable form to produce"};
  Gaudi::Property<std::string> m_idHelperKey{this, "IdHelper", IdHelperTraits<ID>::storeKey,
                                             "Detector store key of the identifier helper"};

  const ID* m_idHelper{nullptr};
};

/**
 * @brief Rebuild an RDO container from the persistent class that was streamed.
 *
 * @tparam TRANS the transient container, e.g. @c PixelRDO_Container
 * @tparam PERS  its persistent form, e.g. @c InDetRawDataContainer_p2
 * @tparam CNV   the T/P converter between them
 * @tparam ID    the identifier helper the converter needs
 */
template <class TRANS, class PERS, class CNV, class ID>
class RdoFromPersistentAlg : public AthReentrantAlgorithm {
public:
  using AthReentrantAlgorithm::AthReentrantAlgorithm;

  virtual StatusCode initialize() override {
    ATH_CHECK(detStore()->retrieve(m_idHelper, m_idHelperKey.value()));
    ATH_CHECK(m_persKey.initialize());
    ATH_CHECK(m_transKey.initialize());

    return StatusCode::SUCCESS;
  }

  virtual StatusCode execute(const EventContext& ctx) const override {
    SG::ReadHandle<PERS> persistent(m_persKey, ctx);
    ATH_CHECK(persistent.isValid());

    auto transient = std::make_unique<TRANS>(m_idHelper->wafer_hash_max());

    CNV converter;
    converter.initialize(m_idHelper);
    converter.persToTrans(persistent.cptr(), transient.get(), msg());

    SG::WriteHandle<TRANS> handle(m_transKey, ctx);
    ATH_CHECK(handle.record(std::move(transient)));
    return StatusCode::SUCCESS;
  }

private:
  SG::ReadHandleKey<PERS> m_persKey{this, "Persistent", "", "Streamable form to read"};
  SG::WriteHandleKey<TRANS> m_transKey{this, "Transient", "", "RDO container to rebuild"};
  Gaudi::Property<std::string> m_idHelperKey{this, "IdHelper", IdHelperTraits<ID>::storeKey,
                                             "Detector store key of the identifier helper"};

  const ID* m_idHelper{nullptr};
};

/// @name The instantiations:
/// @{
class PixelRdoToPersistentAlg
    : public RdoToPersistentAlg<PixelRDO_Container, InDetRawDataContainer_p2, Pixel1RawDataContainerCnv_p2, PixelID> {
public:
  using RdoToPersistentAlg::RdoToPersistentAlg;
};

class PixelRdoFromPersistentAlg
    : public RdoFromPersistentAlg<PixelRDO_Container, InDetRawDataContainer_p2, Pixel1RawDataContainerCnv_p2, PixelID> {
public:
  using RdoFromPersistentAlg::RdoFromPersistentAlg;
};

class StripRdoToPersistentAlg
    : public RdoToPersistentAlg<SCT_RDO_Container, SCT_RawDataContainer_p4, SCT_RawDataContainerCnv_p4, SCT_ID> {
public:
  using RdoToPersistentAlg::RdoToPersistentAlg;
};

class StripRdoFromPersistentAlg
    : public RdoFromPersistentAlg<SCT_RDO_Container, SCT_RawDataContainer_p4, SCT_RawDataContainerCnv_p4, SCT_ID> {
public:
  using RdoFromPersistentAlg::RdoFromPersistentAlg;
};
/// @}

}  // namespace InDetRdoCnv

#endif  // INDETEVENTATHENAPOOL_RDOPERSISTENTALGS_H
