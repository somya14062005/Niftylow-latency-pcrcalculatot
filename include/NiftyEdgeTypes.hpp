#pragma once
#include <cstdint>
#include <array>
#include <atomic>
#include <type_traits>
namespace NiftyEdge {
constexpr size_t NUM_STRIKES = 61;
struct alignas(64) OptionContract {
    double strike_price;
    double ltp;
    uint64_t open_interest;
    uint64_t volume;
    double bid;
    double ask;
    uint32_t implied_volatility_bps;
    uint32_t flags;
};
static_assert(sizeof(OptionContract) == 64, "OptionContract size error");
static_assert(alignof(OptionContract) == 64, "OptionContract align error");
static_assert(std::is_trivially_copyable_v<OptionContract>, "Not trivially copyable");
struct OptionChainBuffer {
    std::array<OptionContract, NUM_STRIKES> calls;
    std::array<OptionContract, NUM_STRIKES> puts;
};
struct SharedMemoryLayout {
    std::atomic<uint64_t> sequence_number;
    std::atomic<uint32_t> active_buffer_index;
    uint32_t padding;
    uint64_t last_updated_ns;
    std::array<OptionChainBuffer, 2> buffers;
};
}
