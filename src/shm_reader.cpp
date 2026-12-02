#include "NiftyEdgeTypes.hpp"
#include <iostream>
#include <cmath>
#include <limits>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <thread>
#include <chrono>

enum class Sentiment { BULLISH, BEARISH, NEUTRAL, INVALID };
struct PcrResult { double pcr; Sentiment sentiment; bool is_valid; };

inline PcrResult compute_pcr_and_sentiment(double total_call_oi, double total_put_oi) {
    if (total_call_oi <= 0.0) {
        return { std::numeric_limits<double>::quiet_NaN(), Sentiment::INVALID, false };
    }
    double pcr = total_put_oi / total_call_oi;
    Sentiment sentiment = Sentiment::NEUTRAL;
    if (pcr > 1.15) sentiment = Sentiment::BULLISH;
    else if (pcr < 0.85) sentiment = Sentiment::BEARISH;
    return { pcr, sentiment, true };
}

bool read_option_chain_safely(const NiftyEdge::SharedMemoryLayout* shm, NiftyEdge::OptionChainBuffer& out_buffer, uint64_t& out_seq) {
    constexpr int MAX_RETRIES = 5;
    for (int attempt = 0; attempt < MAX_RETRIES; ++attempt) {
        uint64_t seq_start = shm->sequence_number.load(std::memory_order_acquire);
        if (seq_start % 2 != 0) {
            std::this_thread::yield();
            continue;
        }
        uint32_t active_idx = shm->active_buffer_index.load(std::memory_order_relaxed);
        if (active_idx > 1) active_idx = 0;
        out_buffer = shm->buffers[active_idx];
        uint64_t seq_end = shm->sequence_number.load(std::memory_order_acquire);
        if (seq_start == seq_end) {
            out_seq = seq_start;
            return true;
        }
    }
    return false;
}

int main() {
    std::cout << "[SHM Reader] Starting reader daemon...\n";
    const char* shm_name = "/nifty_edge_shm";
    int shm_fd = shm_open(shm_name, O_RDONLY, 0666);
    if (shm_fd == -1) {
        std::cout << "[SHM Reader Notice] Shared memory segment not active yet (writer not started). Exiting cleanly.\n";
        return 0;
    }
    void* ptr = mmap(0, sizeof(NiftyEdge::SharedMemoryLayout), PROT_READ, MAP_SHARED, shm_fd, 0);
    if (ptr == MAP_FAILED) {
        std::cerr << "[SHM Reader Error] mmap failed\n";
        return 1;
    }
    auto* shm = static_cast<NiftyEdge::SharedMemoryLayout*>(ptr);
    std::cout << "[SHM Reader] Attached successfully to shared memory!\n";
    NiftyEdge::OptionChainBuffer buffer;
    uint64_t seq = 0;
    if (read_option_chain_safely(shm, buffer, seq)) {
        std::cout << "[SHM Reader] Successfully read frame at sequence number: " << seq << "\n";
    }
    return 0;
}
