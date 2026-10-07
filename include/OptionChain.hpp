#ifndef OPTION_CHAIN_HPP
#define OPTION_CHAIN_HPP

#include <cstddef>
#include <array>
#include "OptionContract.hpp"

// Fixed 61 strikes for Nifty/Sensex option chain (30 OTM, 1 ATM, 30 ITM)
constexpr size_t NUM_STRIKES = 61;

struct alignas(64) OptionChain {
    // Contiguous cache-aligned arrays for Calls and Puts to eliminate heap allocations
    alignas(64) std::array<OptionContract, NUM_STRIKES> calls;
    alignas(64) std::array<OptionContract, NUM_STRIKES> puts;
    uint64_t frame_sequence_number;
    uint64_t last_update_timestamp_ns;
};

#endif // OPTION_CHAIN_HPP
