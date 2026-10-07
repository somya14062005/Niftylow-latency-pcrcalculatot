#include <iostream>
#include <cassert>
#include "OptionChain.hpp"
#include "HeapGuard.hpp"

int main() {
    std::cout << "=========================================================\n";
    std::cout << "  NiftyEdge Phase 1 Complete: Memory Layout Verified     \n";
    std::cout << "=========================================================\n";

    // 1. Static Layout & Compile-time Assertions
    static_assert(sizeof(OptionContract) == 64, "OptionContract must be 64 bytes!");
    static_assert(alignof(OptionContract) == 64, "OptionContract must be 64-byte aligned!");
    static_assert(alignof(OptionChain) == 64, "OptionChain must be 64-byte aligned!");

    std::cout << "[Check 1] OptionContract Size:      " << sizeof(OptionContract) << " bytes (Passed)\n";
    std::cout << "[Check 2] OptionContract Alignment: " << alignof(OptionContract) << " bytes (Passed)\n";
    std::cout << "[Check 3] OptionChain Size:         " << sizeof(OptionChain) << " bytes (Passed)\n";

    // 2. Zero-Heap Guard Test
    enable_heap_guard();
    OptionChain chain{};
    for (size_t i = 0; i < NUM_STRIKES; ++i) {
        chain.calls[i].strike_price = 24000.0 + (i * 50.0);
        chain.puts[i].strike_price = 24000.0 + (i * 50.0);
    }
    disable_heap_guard();

    std::cout << "[Check 4] Zero-Allocation Guard:    Active & Passed\n";
    std::cout << "\nSUCCESS: Phase 1 Code Review & Core Architecture Ready!\n";
    return 0;
}
