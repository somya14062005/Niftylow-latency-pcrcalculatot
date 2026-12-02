#include <iostream>
#include <chrono>
#include <thread>
#include "SharedMemoryBuffer.hpp"
#include "HeapGuard.hpp"

int main() {
    std::cout << "=====================================================\n";
    std::cout << "  Day 15: Standalone Double-Buffered Writer (P1)     \n";
    std::cout << "=====================================================\n";

    SharedMemoryBuffer producer_shm(true);
    SharedMemoryLayout* layout = producer_shm.get_layout();

    std::cout << "[Writer] Shared memory initialized at: " << static_cast<void*>(layout) << "\n";

    enable_heap_guard();

    for (size_t iter = 1; iter <= 10; ++iter) {
        layout->heartbeat_counter = iter;
        layout->last_updated_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::high_resolution_clock::now().time_since_epoch()).count();

        // 1. Get reference to offline inactive buffer
        OptionChain& write_buf = layout->get_inactive_buffer();

        // 2. Populate ticks into inactive buffer
        for (size_t i = 0; i < NUM_STRIKES; ++i) {
            double base_strike = 24000.0 + (i * 50.0);
            
            write_buf.calls[i].strike_price = base_strike;
            write_buf.calls[i].last_price = 150.0 + (i * 1.5) + (iter * 0.10);
            write_buf.calls[i].timestamp_ns = layout->last_updated_ns;

            write_buf.puts[i].strike_price = base_strike;
            write_buf.puts[i].last_price = 120.0 - (i * 0.8) + (iter * 0.05);
            write_buf.puts[i].timestamp_ns = layout->last_updated_ns;
        }

        // 3. Lock-free swap buffer index
        layout->swap_buffers();

        std::cout << "[Writer Tick " << iter << "] Updated 61 strikes ATM Call Price: " 
                  << write_buf.calls[30].last_price << " INR\n";

        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }

    disable_heap_guard();

    std::cout << "\nSUCCESS: Day 15 Writer Process Finished Ping-Pong Tick Generation!\n";
    return 0;
}
