// Copyright (C) 2002-2026 CERN for the benefit of the ATLAS collaboration
#ifndef ATHALPAKAINTERFACES_QUEUEHANDLE_H
#define ATHALPAKAINTERFACES_QUEUEHANDLE_H

// Alpaka include(s).
#include <alpaka/dev/Traits.hpp>
#include <alpaka/queue/Traits.hpp>
#include <alpaka/wait/Traits.hpp>

// System include(s).
#include <cassert>
#include <concepts>
#include <memory>
#include <string>
#include <type_traits>
#include <typeindex>
#include <typeinfo>

namespace AthAlpaka {

/// A native Alpaka queue type (not const, and not a reference), such as
/// @c AthAlpaka::Queue
template <typename T>
concept NativeQueue =
    std::same_as<T, std::remove_cvref_t<T>> && ::alpaka::isQueue<T>;

/// Owner of one native Alpaka queue, with the queue's type hidden
///
/// The service that creates a queue owns its handle. Algorithms get a const
/// pointer to the handle from the queue tool, and take the native queue out
/// with @c get<T>(). The class names no backend type, so libraries built for
/// different backends could share it.
///
/// How it works: the handle keeps the queue as a @c void*. In @c set(),
/// where the real type of the queue is still known, it also keeps that type,
/// and plain functions that delete the queue, wait for it and return the name
/// of its device.
///
/// The handle can only be moved, not copied.
///
class QueueHandle {

 private:
  /// Function deleting the native queue
  using DeleteFunc = void (*)(void*);
  /// Function waiting for the native queue
  using WaitFunc = void (*)(const void*);
  /// Function returning the name of the native queue's device
  using DeviceNameFunc = std::string (*)(const void*);
  /// Owning pointer to the native queue
  using QueuePtr = std::unique_ptr<void, DeleteFunc>;

 public:
  /// Take ownership of a native Alpaka queue
  template <NativeQueue QUEUE>
  void set(std::unique_ptr<QUEUE> queue) {
    assert(queue);
    // Lambdas without captures convert to plain function pointers.
    m_queue = QueuePtr(queue.release(),
                       [](void* q) { delete static_cast<QUEUE*>(q); });
    m_type = typeid(QUEUE);
    m_wait = [](const void* q) {
      ::alpaka::wait(*static_cast<const QUEUE*>(q));
    };
    m_deviceName = [](const void* q) {
      const QUEUE& native = *static_cast<const QUEUE*>(q);
      return ::alpaka::getName(::alpaka::getDev(native));
    };
  }

  /// The native queue, or @c nullptr if the handle is empty or holds a queue
  /// of another type
  ///
  /// The queue is not const, even though this function is, because Alpaka
  /// needs a non-const queue to add work to it.
  template <NativeQueue QUEUE>
  QUEUE* get() const {
    if (!m_queue || m_type != typeid(QUEUE)) {
      return nullptr;
    }
    return static_cast<QUEUE*>(m_queue.get());
  }

  /// Wait for all work in the queue to finish
  void synchronize() const {
    if (m_queue) {
      m_wait(m_queue.get());
    }
  }

  /// Name of the device of the queue
  std::string deviceName() const {
    if (!m_queue) {
      return "<empty>";
    }
    return m_deviceName(m_queue.get());
  }

  /// Whether the handle holds a queue
  explicit operator bool() const { return m_queue != nullptr; }

 private:
  /// The native queue. An empty handle needs no deleter, because
  /// @c std::unique_ptr only calls the deleter for a non-null pointer.
  QueuePtr m_queue{nullptr, nullptr};
  /// The type of the native queue
  std::type_index m_type{typeid(void)};
  /// Waits for the native queue
  WaitFunc m_wait = nullptr;
  /// Returns the name of the native queue's device
  DeviceNameFunc m_deviceName = nullptr;

};  // class QueueHandle

}  // namespace AthAlpaka

#endif  // ATHALPAKAINTERFACES_QUEUEHANDLE_H
