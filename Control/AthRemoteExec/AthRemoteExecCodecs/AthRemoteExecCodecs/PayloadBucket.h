/*
  Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
*/
#ifndef ATHREMOTEEXEC_PAYLOADBUCKET_H
#define ATHREMOTEEXEC_PAYLOADBUCKET_H

#include <AthenaKernel/BaseInfo.h>
#include <AthenaKernel/DataBucketBase.h>
#include <TClass.h>

#include <string>
#include <typeinfo>
#include <utility>

namespace AthRemoteExec {

/// A non-templated, minimal implementation of DataBucketBase – for object whose type is only known at the runtime.
class PayloadBucket final : public DataBucketBase {
public:
  /// Pointer to function that knows how to free object passed to it.
  using Destroy = void (*)(void*, std::string_view);

  PayloadBucket(void* object, CLID clid, std::string typeName, Destroy destroy)
      : m_object(object), m_clid(clid), m_typeName(std::move(typeName)), m_destroy(destroy) {
    TClass* cls = TClass::GetClass(m_typeName.c_str());
    m_typeInfo = cls != nullptr ? cls->GetTypeInfo() : nullptr;
  }

  ~PayloadBucket() override {
    if (m_object != nullptr) {
      m_destroy(m_object, m_typeName);
    }
  }

  PayloadBucket(const PayloadBucket&) = delete;
  PayloadBucket& operator=(const PayloadBucket&) = delete;

  virtual const CLID& clID() const override { return m_clid; }
  virtual void* object() override { return m_object; }
  virtual const std::type_info& tinfo() const override { return m_typeInfo != nullptr ? *m_typeInfo : typeid(void); }

  using DataBucketBase::cast;
  virtual void* cast(CLID clid, SG::IRegisterTransient* /*irt*/ = nullptr, bool /*isConst*/ = true) override {
    if (clid == m_clid) {
      return m_object;
    }

    const SG::BaseInfoBase* bases = SG::BaseInfoBase::find(m_clid);
    return bases != nullptr ? bases->cast(m_object, clid) : nullptr;
  }

  virtual void* cast(const std::type_info& typeinfo, SG::IRegisterTransient* /*irt*/ = nullptr,
                     bool /*isConst*/ = true) override {
    if (m_typeInfo != nullptr && typeinfo == *m_typeInfo) {
      return m_object;
    }

    const SG::BaseInfoBase* bases = SG::BaseInfoBase::find(m_clid);
    return bases != nullptr ? bases->cast(m_object, typeinfo) : nullptr;
  }

  virtual void relinquish() override { m_object = nullptr; }
  virtual void lock() override {}

private:
  void* m_object = nullptr;
  CLID m_clid = CLID_NULL;
  std::string m_typeName;
  Destroy m_destroy = nullptr;
  const std::type_info* m_typeInfo = nullptr;
};

}  // namespace AthRemoteExec

#endif  // ATHREMOTEEXEC_PAYLOADBUCKET_H
