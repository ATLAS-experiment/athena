/*
 * Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration.
 */
/**
 * @file CxxUtils/pointer_cast.h
 * @author scott snyder <snyder@bnl.gov>
 * @date Nov, 2026
 * @brief Test for pointer_cast.
 */


#undef NDEBUG
#include "CxxUtils/pointer_cast.h"
#include <cassert>
#include <atomic>
#include <print>


struct B
{
  B() { ++instances; }
  virtual ~B() { --instances; }
  static std::atomic<int> instances;
};
std::atomic<int> B::instances;
struct D : public B
{
};


void test_static_ptr_cast()
{
  std::println ("test_static_ptr_cast");

  D d;
  B* b = &d;
  const B* cb = &d;

  assert (CxxUtils::static_ptr_cast<D>(b) == &d);
  assert (CxxUtils::static_ptr_cast<const D>(cb) == &d);
}


void test_dynamic_ptr_cast()
{
  std::println ("test_dynamic_ptr_cast");

  assert (B::instances == 0);

  std::unique_ptr<B> b1 = std::make_unique<D>();
  assert (B::instances == 1);
  std::unique_ptr<D> d1 = CxxUtils::dynamic_ptr_cast<D> (std::move(b1));
  assert (d1 != nullptr);
  assert (B::instances == 1);
  d1.reset();

  b1 = std::make_unique<B>();
  assert (B::instances == 1);
  d1 = CxxUtils::dynamic_ptr_cast<D> (std::move(b1));
  assert (d1 == nullptr);
  assert (B::instances == 0);
}


int main()
{
  std::println ("CxxUtils/pointer_cast_test");
  test_static_ptr_cast();
  test_dynamic_ptr_cast();
  return 0;
}
