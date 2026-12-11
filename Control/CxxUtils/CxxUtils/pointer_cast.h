// This file's extension implies that it's C, but it's really -*- C++ -*-.
/*
 * Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration.
 */
/**
 * @file CxxUtils/pointer_cast.h
 * @author scott snyder <snyder@bnl.gov>
 * @date Nov, 2026
 * @brief Helpers for casting smart pointers.
 *
 * C++ has static_ptr_cast that handles a shared_ptr, but not for unique_ptr.
 * (This is proposed for the next standard version after C++26.)
 */


#ifndef CXXUTILS_POINTER_CAST_H
#define CXXUTILS_POINTER_CAST_H


#include <memory>


namespace CxxUtils {


/**
 * @brief Function version of static_cast for plain pointers.
 */
template <class T, class U>
T* static_ptr_cast (U* p)
{
  return static_cast<T*>(p);
}


/**
 * @brief Function version of static_cast for unique_ptr.
 */
template <class T, class U>
std::unique_ptr<T> static_ptr_cast (std::unique_ptr<U> p)
{
  return std::unique_ptr<T> (static_cast<T*> (p.release()));
}


/**
 * @brief Function version of dynamic_cast for plain pointers.
 */
template <class T, class U>
T* dynamic_ptr_cast (U* p)
{
  return dynamic_cast<T*>(p);
}


/**
 * @brief Function version of dynamic_cast for unique_ptr.
 */
template <class T, class U>
std::unique_ptr<T> dynamic_ptr_cast (std::unique_ptr<U> p)
{
  U* uptr = p.release();
  T* tptr = dynamic_cast<T*> (uptr);
  if (!tptr) {
    delete uptr;
  }
  return std::unique_ptr<T> (tptr);
}


} // namespace CxxUtils


#endif // not CXXUTILS_POINTER_CAST_H
