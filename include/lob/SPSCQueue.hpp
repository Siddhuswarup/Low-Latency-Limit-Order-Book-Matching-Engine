#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <type_traits>

namespace lob {

// MSVC warns (C4324) when alignment causes padding. That's expected here and not harmful.
// We suppress it locally to keep builds clean.
#if defined(_MSC_VER)
#pragma warning(push)
#pragma warning(disable : 4324)
#endif

template <typename T, std::size_t CapacityPow2>
class SPSCQueue {
  static_assert((CapacityPow2 & (CapacityPow2 - 1)) == 0, "Capacity must be power of 2");
  static_assert(CapacityPow2 <= static_cast<std::size_t>(UINT32_MAX),
                "Capacity too large for 32-bit indexing");
  static_assert(std::is_trivially_copyable_v<T>, "T must be trivially copyable");

public:
  bool push(const T& v) noexcept {
    const std::uint32_t head = head_.load(std::memory_order_relaxed);
    const std::uint32_t next = (head + 1u) & mask_;
    if (next == tail_.load(std::memory_order_acquire)) return false; // full
    buffer_[head] = v;
    head_.store(next, std::memory_order_release);
    return true;
  }

  bool pop(T& out) noexcept {
    const std::uint32_t tail = tail_.load(std::memory_order_relaxed);
    if (tail == head_.load(std::memory_order_acquire)) return false; // empty
    out = buffer_[tail];
    tail_.store((tail + 1u) & mask_, std::memory_order_release);
    return true;
  }

  std::uint32_t approx_size() const noexcept {
    const std::uint32_t h = head_.load(std::memory_order_acquire);
    const std::uint32_t t = tail_.load(std::memory_order_acquire);
    return (h - t) & mask_;
  }

private:
  static constexpr std::uint32_t mask_ = static_cast<std::uint32_t>(CapacityPow2 - 1u);

  alignas(64) std::atomic<std::uint32_t> head_{0};
  alignas(64) std::atomic<std::uint32_t> tail_{0};

  // NOTE: buffer can be huge (e.g. 65k entries). We keep it as a member,
  // but we do NOT add alignas(64) to avoid extra padding warnings.
  T buffer_[CapacityPow2]{};
};

#if defined(_MSC_VER)
#pragma warning(pop)
#endif

} // namespace lob
