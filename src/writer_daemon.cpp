#include "NiftyEdgeTypes.hpp"
#include <iostream>
#include <new>
#include <cmath>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <thread>
#include <chrono>

int main() {
    std::cout << "[Writer Daemon] Initializing NiftyEdge shared memory writer...\n";
    const char* shm_name = "/nifty_edge_shm";
    shm_unlink(shm_name);
    int shm_fd = shm_open(shm_name, O_CREAT | O_RDWR, 0666);
    if (shm_fd == -1) {
        std::cerr << "[Writer Error] shm_open failed\n";
        return 1;
    }
    if (ftruncate(shm_fd, sizeof(NiftyEdge::SharedMemoryLayout)) == -1) {
        std::cerr << "[Writer Error] ftruncate failed\n";
        return 1;
    }
    void* ptr = mmap(0, sizeof(NiftyEdge::SharedMemoryLayout), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (ptr == MAP_FAILED) {
        std::cerr << "[Writer Error] mmap failed\n";
        return 1;
    }
    // Value-initialize via placement new to safely handle atomics without memset
    auto* shm = new (ptr) NiftyEdge::SharedMemoryLayout{};
    std::cout << "[Writer Daemon] Shared memory segment created and mapped at " << shm_name << "\n";
    for (int tick = 1; tick <= 5; ++tick) {
        uint32_t active_idx = shm->active_buffer_index.load(std::memory_order_relaxed);
        uint32_t next_idx = 1 - active_idx;
        uint64_t current_seq = shm->sequence_number.load(std::memory_order_relaxed);
        shm->sequence_number.store(current_seq + 1, std::memory_order_release);
        auto& target_buffer = shm->buffers[next_idx];
        for (size_t i = 0; i < NiftyEdge::NUM_STRIKES; ++i) {
            target_buffer.calls[i].strike_price = 24000.0 + (i * 50.0);
            target_buffer.calls[i].ltp = 150.0 + tick;
            target_buffer.calls[i].open_interest = 100000UL + (tick * 1000);
            target_buffer.puts[i].strike_price = 24000.0 + (i * 50.0);
            target_buffer.puts[i].ltp = 120.0 - tick;
            target_buffer.puts[i].open_interest = 120000UL + (tick * 1500);
        }
        shm->last_updated_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::high_resolution_clock::now().time_since_epoch()).count();
        shm->active_buffer_index.store(next_idx, std::memory_order_release);
        shm->sequence_number.store(current_seq + 2, std::memory_order_release);
        std::cout << "[Writer Daemon] Published tick " << tick << " | Seq: " << (current_seq + 2) << "\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    std::cout << "[Writer Daemon] Simulation complete.\n";
    shm_unlink(shm_name);
    return 0;
}
