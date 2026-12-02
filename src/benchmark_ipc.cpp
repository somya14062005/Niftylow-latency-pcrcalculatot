#include <iostream>
#include <chrono>
#include <cassert>
#include "SharedMemoryBuffer.hpp"
#include "HeapGuard.hpp"

constexpr size_t BENCHMARK_ITERATIONS = 5'000'000;

int main() {
    std::cout << "=========================================================\n";
    std::cout << "  Day 15: Double-Buffered Sub-200ns Latency Suite        \n";
    std::cout << "=========================================================\n\n";

    SharedMemoryBuffer producer(true);
    SharedMemoryBuffer consumer(false);

    SharedMemoryLayout* writer_layout = producer.get_layout();
    const SharedMemoryLayout* reader_layout = consumer.get_layout();

    assert(writer_layout != nullptr && reader_layout != nullptr);

    // Warm up CPU L1/L3 caches
    for (size_t i = 0; i < 100'000; ++i) {
        OptionChain& w_buf = writer_layout->get_inactive_buffer();
        w_buf.calls[30].last_price = 195.0 + i;
        writer_layout->swap_buffers();
        const OptionChain& r_buf = reader_layout->get_active_buffer();
        (void)r_buf.calls[30].last_price;
    }

    enable_heap_guard();

    auto start_time = std::chrono::high_resolution_clock::now();

    for (size_t iter = 0; iter < BENCHMARK_ITERATIONS; ++iter) {
        OptionChain& w_buf = writer_layout->get_inactive_buffer();
        w_buf.calls[30].last_price = 195.50 + (iter & 0x7);
        writer_layout->swap_buffers();

        const OptionChain& r_buf = reader_layout->get_active_buffer();
        double read_price = r_buf.calls[30].last_price;
        (void)read_price;
    }

    auto end_time = std::chrono::high_resolution_clock::now();

    disable_heap_guard();

    auto total_duration_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end_time - start_time).count();
    double avg_latency_ns = static_cast<double>(total_duration_ns) / BENCHMARK_ITERATIONS;
    double ops_per_sec = (static_cast<double>(BENCHMARK_ITERATIONS) / total_duration_ns) * 1'000'000'000.0;

    std::cout << "[Benchmark Results]:\n";
    std::cout << " - Total Iterations:   " << BENCHMARK_ITERATIONS << " updates\n";
    std::cout << " - Total Time Elapsed: " << total_duration_ns / 1'000'000.0 << " ms\n";
    std::cout << " - Average Latency:    " << avg_latency_ns << " ns/op\n";
    std::cout << " - Throughput Rate:    " << ops_per_sec / 1'000'000.0 << " Million Ops/sec\n\n";

    if (avg_latency_ns < 200.0) {
        std::cout << "[SLA CHECK PASSED] Double-buffered memory transport completed in " 
                  << avg_latency_ns << " ns (< 200 ns requirement)!\n";
    } else {
        std::cout << "[SLA CHECK WARNING] Average latency (" << avg_latency_ns << " ns) exceeded 200 ns limit.\n";
    }

    std::cout << "\nSUCCESS: Day 15 Latency Benchmark Complete!\n";
    return 0;
}
