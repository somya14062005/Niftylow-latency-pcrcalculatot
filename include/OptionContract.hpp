#ifndef OPTION_CONTRACT_HPP
#define OPTION_CONTRACT_HPP

#include <cstdint>

// Align structure to 64-byte CPU cache lines to prevent cache line splitting
struct alignas(64) OptionContract {
    uint64_t timestamp_ns; // 8 bytes: Epoch timestamp in nanoseconds
    double strike_price;   // 8 bytes: Strike price
    double last_price;     // 8 bytes: Traded price
    double bid_price;      // 8 bytes: Best bid
    double ask_price;      // 8 bytes: Best ask
    uint32_t bid_size;     // 4 bytes: Bid volume
    uint32_t ask_size;     // 4 bytes: Ask volume
    uint32_t volume;       // 4 bytes: Total traded volume
    uint32_t open_interest;// 4 bytes: Open interest
    char option_type;      // 1 byte : 'C' for Call, 'P' for Put
    char symbol[7];        // 7 bytes: e.g. "NIFTY\0" padding to total 64 bytes
};

#endif // OPTION_CONTRACT_HPP
