#include <iostream>
#include <chrono>
#include <thread>
#include <cassert>
#include "SharedMemoryBuffer.hpp"
#include "HeapGuard.hpp"

int main() {
    std::cout << "=====================================================\n";
    std::cout << "  Day 15: Standalone Double-Buffered Reader (P2)     \n";
    std::cout << "=====================================================\n";

    SharedMemoryBuffer consumer_shm(false);
    const SharedMemoryLayout* layout = consumer_shm.get_layout();

    std::cout << "[Reader] Attached to SHM at: " << static_cast<const void*>(layout) << "\n";

    enable_heap_guard();

    uint64_t last_seen_heartbeat = 0;

    for (size_t reads = 0; reads < 10; ++reads) {
        if (layout->heartbeat_counter > last_seen_heartbeat) {
            last_seen_heartbeat = layout->heartbeat_counter;

            // Always read zero-copy from whichever buffer is currently marked active
            const OptionChain& active_buf = layout->get_active_buffer();
            const OptionContract& atm_call = active_buf.calls[30];
            const OptionContract& atm_put = active_buf.puts[30];

            std::cout << "[Reader Received - Heartbeat " << last_seen_heartbeat << "] "
                      << "Strike: " << atm_call.strike_price 
                      << " | Call LTP: " << atm_call.last_price 
                      << " | Put LTP: " << atm_put.last_price << "\n";
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(250));
    }

    disable_heap_guard();

    std::cout << "\nSUCCESS: Day 15 Standalone Zero-Copy Reader Process Complete!\n";
    return 0;
}
