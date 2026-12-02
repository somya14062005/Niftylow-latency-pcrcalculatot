#ifndef CACHE_PADDED_HPP
#define CACHE_PADDED_HPP

#include <cstddef>
#include <atomic>
#include <new>

// Cache line size constant for x86_64 architectures
constexpr size_t HARDWARE_CACHE_LINE_SIZE = 64;

// Wrapper template that pads data structures to 64-byte boundaries to eliminate false sharing
template <typename T>
struct alignas(HARDWARE_CACHE_LINE_SIZE) CachePadded {
    T value;

    // Explicit padding bytes ensuring structure fills out a complete 64-byte boundary
    static constexpr size_t padding_bytes = (sizeof(T) % HARDWARE_CACHE_LINE_SIZE == 0)
        ? 0
        : (HARDWARE_CACHE_LINE_SIZE - (sizeof(T) % HARDWARE_CACHE_LINE_SIZE));

    uint8_t padding[padding_bytes > 0 ? padding_bytes : 1];

    CachePadded() : value() {}
    explicit CachePadded(const T& val) : value(val) {}

    T* operator->() noexcept { return &value; }
    const T* operator->() const noexcept { return &value; }

    T& operator*() noexcept { return value; }
    const T& operator*() const noexcept { return value; }
};

#endif // CACHE_PADDED_HPP
