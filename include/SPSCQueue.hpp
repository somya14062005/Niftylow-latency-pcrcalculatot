#ifndef SPSC_QUEUE_HPP
#define SPSC_QUEUE_HPP

#include <array>
#include <atomic>
#include <cstddef>
#include <cassert>
#include "OptionContract.hpp"

// Power-of-two capacity for bitwise AND index calculation (& (CAPACITY - 1))
template <typename T, size_t CAPACITY = 1024>
class SPSCQueue {
    static_assert((CAPACITY & (CAPACITY - 1)) == 0, "CAPACITY must be a power of two!");

public:
    SPSCQueue() : head_(0), tail_(0) {}

    // Producer enqueue operation (Lock-Free)
    bool push(const T& item) noexcept {
        const size_t current_tail = tail_.load(std::memory_order_relaxed);
        const size_t current_head = head_.load(std::memory_order_acquire);

        if ((current_tail - current_head) >= CAPACITY) {
            return false; // Queue full
        }

        ring_buffer_[current_tail & (CAPACITY - 1)] = item;
        tail_.store(current_tail + 1, std::memory_order_release);
        return true;
    }

    // Consumer dequeue operation (Lock-Free)
    bool pop(T& item) noexcept {
        const size_t current_head = head_.load(std::memory_order_relaxed);
        const size_t current_tail = tail_.load(std::memory_order_acquire);

        if (current_head == current_tail) {
            return false; // Queue empty
        }

        item = ring_buffer_[current_head & (CAPACITY - 1)];
        head_.store(current_head + 1, std::memory_order_release);
        return true;
    }

    size_t size() const noexcept {
        const size_t current_head = head_.load(std::memory_order_relaxed);
        const size_t current_tail = tail_.load(std::memory_order_relaxed);
        return current_tail >= current_head ? current_tail - current_head : 0;
    }

    bool empty() const noexcept {
        return size() == 0;
    }

private:
    alignas(64) std::atomic<size_t> head_;
    alignas(64) std::atomic<size_t> tail_;
    alignas(64) std::array<T, CAPACITY> ring_buffer_;
};

#endif // SPSC_QUEUE_HPP
