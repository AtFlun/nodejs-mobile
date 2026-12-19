// Copyright 2026 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_ATOMIC_REF_ANDROID_H_
#define V8_BASE_ATOMIC_REF_ANDROID_H_

// NDK r27/r28 libc++ lacks std::atomic_ref.
// Fall back to clang __atomic_* builtins on Android only.
#include <atomic>

#if defined(__ANDROID__) && !defined(__cpp_lib_atomic_ref)

#include <type_traits>

namespace std {
template <typename T>
struct atomic_ref {
  static_assert(std::is_trivially_copyable<T>::value, "T must be trivially copyable");
  using value_type = T;
  static constexpr size_t required_alignment = alignof(T);
  explicit atomic_ref(T& obj) noexcept : ptr_(&obj) {}
  atomic_ref(const atomic_ref&) noexcept = default;
  T load(memory_order order = memory_order_seq_cst) const noexcept {
    return __atomic_load_n(ptr_, static_cast<int>(order));
  }
  void store(T desired, memory_order order = memory_order_seq_cst) noexcept {
    __atomic_store_n(ptr_, desired, static_cast<int>(order));
  }
  T exchange(T desired, memory_order order = memory_order_seq_cst) noexcept {
    return __atomic_exchange_n(ptr_, desired, static_cast<int>(order));
  }
  bool compare_exchange_weak(T& expected, T desired,
                             memory_order success, memory_order failure) noexcept {
    return __atomic_compare_exchange_n(ptr_, &expected, desired, true,
                                       static_cast<int>(success), static_cast<int>(failure));
  }
  bool compare_exchange_strong(T& expected, T desired,
                               memory_order success, memory_order failure) noexcept {
    return __atomic_compare_exchange_n(ptr_, &expected, desired, false,
                                       static_cast<int>(success), static_cast<int>(failure));
  }
  bool compare_exchange_weak(T& expected, T desired,
                             memory_order order = memory_order_seq_cst) noexcept {
    return compare_exchange_weak(expected, desired, order, order);
  }
  bool compare_exchange_strong(T& expected, T desired,
                               memory_order order = memory_order_seq_cst) noexcept {
    return compare_exchange_strong(expected, desired, order, order);
  }
  T fetch_add(T arg, memory_order order = memory_order_seq_cst) noexcept {
    return __atomic_fetch_add(ptr_, arg, static_cast<int>(order));
  }
  T fetch_sub(T arg, memory_order order = memory_order_seq_cst) noexcept {
    return __atomic_fetch_sub(ptr_, arg, static_cast<int>(order));
  }
  T fetch_and(T arg, memory_order order = memory_order_seq_cst) noexcept {
    return __atomic_fetch_and(ptr_, arg, static_cast<int>(order));
  }
  T fetch_or(T arg, memory_order order = memory_order_seq_cst) noexcept {
    return __atomic_fetch_or(ptr_, arg, static_cast<int>(order));
  }
  T fetch_xor(T arg, memory_order order = memory_order_seq_cst) noexcept {
    return __atomic_fetch_xor(ptr_, arg, static_cast<int>(order));
  }
private:
  T* ptr_;
};
}  // namespace std

#endif  // __ANDROID__ && !__cpp_lib_atomic_ref

#endif  // V8_BASE_ATOMIC_REF_ANDROID_H_