#ifndef SHARED_MEMORY_BUFFER_HPP
#define SHARED_MEMORY_BUFFER_HPP

#include <iostream>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <cstring>
#include <cassert>
#include <chrono>
#include <atomic>
#include <new>
#include "OptionChain.hpp"

constexpr const char* SHM_NAME = "/nifty_edge_shm";

// Day 18: Enhanced Layout with Atomic Sequence Tracking
struct alignas(64) SharedMemoryLayout {
    uint64_t writer_pid{0};
    uint64_t heartbeat_counter{0};
    uint64_t last_updated_ns{0};
    bool is_clean_shutdown{false};

    // Monotonically increasing sequence number bumped on every swap
    alignas(64) std::atomic<uint64_t> sequence_number{0};

    // Active Index (0 = Buffer A active, 1 = Buffer B active)
    alignas(64) std::atomic<uint8_t> active_buffer_index{0};

    alignas(64) OptionChain buffer_a{};
    alignas(64) OptionChain buffer_b{};

    // Read Path: Acquire memory order barrier guarantees zero stale cache reads
    const OptionChain& get_active_buffer() const noexcept {
        uint8_t idx = active_buffer_index.load(std::memory_order_acquire);
        return (idx == 0) ? buffer_a : buffer_b;
    }

    // Write Path: Access offline buffer for zero-lock updates
    OptionChain& get_inactive_buffer() noexcept {
        uint8_t idx = active_buffer_index.load(std::memory_order_relaxed);
        return (idx == 0) ? buffer_b : buffer_a;
    }

    // Atomic fetch_xor(1) swap with acquire-release barrier & sequence bump
    uint8_t swap_buffers() noexcept {
        sequence_number.fetch_add(1, std::memory_order_relaxed);
        return active_buffer_index.fetch_xor(1, std::memory_order_acq_rel);
    }
};

class SharedMemoryBuffer {
public:
    SharedMemoryBuffer(bool is_creator) 
        : is_creator_(is_creator), shm_fd_(-1), mapped_addr_(nullptr), layout_(nullptr) {
        
        if (is_creator_) {
            shm_unlink(SHM_NAME);
            shm_fd_ = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
            assert(shm_fd_ != -1 && "[Process 1] Failed to create POSIX shared memory!");

            int res = ftruncate(shm_fd_, sizeof(SharedMemoryLayout));
            assert(res == 0 && "[Process 1] Failed to run ftruncate()!");
        } else {
            shm_fd_ = shm_open(SHM_NAME, O_RDWR, 0666);
            assert(shm_fd_ != -1 && "[Process 2] Failed to attach via shm_open()!");
        }

        mapped_addr_ = mmap(nullptr, sizeof(SharedMemoryLayout),
                            PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd_, 0);
        assert(mapped_addr_ != MAP_FAILED && "Failed to map shared memory!");

        if (is_creator_) {
            layout_ = new (mapped_addr_) SharedMemoryLayout();
            layout_->writer_pid = static_cast<uint64_t>(getpid());
            layout_->is_clean_shutdown = false;
            layout_->active_buffer_index.store(0, std::memory_order_relaxed);
            layout_->sequence_number.store(0, std::memory_order_relaxed);
        } else {
            layout_ = static_cast<SharedMemoryLayout*>(mapped_addr_);
        }
    }

    ~SharedMemoryBuffer() {
        if (is_creator_ && layout_) {
            layout_->is_clean_shutdown = true;
        }
        detach_and_cleanup();
    }

    // Day 18 Lockless Reader Accessors (std::memory_order_acquire)
    const OptionChain& read_active_option_chain() const noexcept {
        assert(layout_ != nullptr && "Shared memory layout unmapped!");
        return layout_->get_active_buffer();
    }

    const OptionContract& read_atm_call(size_t atm_index = 30) const noexcept {
        assert(layout_ != nullptr && "Shared memory layout unmapped!");
        assert(atm_index < NUM_STRIKES && "ATM Strike index out of bounds!");
        return layout_->get_active_buffer().calls[atm_index];
    }

    const OptionContract& read_atm_put(size_t atm_index = 30) const noexcept {
        assert(layout_ != nullptr && "Shared memory layout unmapped!");
        assert(atm_index < NUM_STRIKES && "ATM Strike index out of bounds!");
        return layout_->get_active_buffer().puts[atm_index];
    }

    // Lockless reader helper to poll current write sequence number
    uint64_t get_sequence_number() const noexcept {
        return layout_ ? layout_->sequence_number.load(std::memory_order_acquire) : 0;
    }

    bool is_producer_alive(uint64_t max_stale_ns = 1'000'000'000ULL) const noexcept {
        if (!layout_) return false;
        if (layout_->is_clean_shutdown) return false;

        uint64_t now_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::high_resolution_clock::now().time_since_epoch()).count();

        return (now_ns - layout_->last_updated_ns) <= max_stale_ns;
    }

    void update_heartbeat() noexcept {
        if (!layout_) return;
        layout_->heartbeat_counter++;
        layout_->last_updated_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::high_resolution_clock::now().time_since_epoch()).count();
    }

    void detach_and_cleanup() noexcept {
        if (mapped_addr_ && mapped_addr_ != MAP_FAILED) {
            munmap(mapped_addr_, sizeof(SharedMemoryLayout));
            mapped_addr_ = nullptr;
        }
        if (shm_fd_ != -1) {
            close(shm_fd_);
            shm_fd_ = -1;
        }
        if (is_creator_) {
            shm_unlink(SHM_NAME);
        }
    }

    SharedMemoryLayout* get_layout() noexcept {
        return layout_;
    }

private:
    bool is_creator_;
    int shm_fd_;
    void* mapped_addr_;
    SharedMemoryLayout* layout_;
};

#endif // SHARED_MEMORY_BUFFER_HPP
