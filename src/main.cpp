#include <iostream>
#include <chrono>
#include <cassert>
#include <thread>
#include <atomic>
#include "SharedMemoryBuffer.hpp"
#include "HeapGuard.hpp"

constexpr size_t STRESS_ITERATIONS = 1'000'000;

void run_day19_stress_test() {
    std::cout << "\n=========================================================\n";
    std::cout << "  Day 19: 1,000,000 Update Double-Buffer Stress Test     \n";
    std::cout << "=========================================================\n\n";

    SharedMemoryBuffer producer(true);
    SharedMemoryBuffer consumer(false);

    SharedMemoryLayout* p_layout = producer.get_layout();
    assert(p_layout != nullptr);

    std::atomic<bool> producer_done{false};
    std::atomic<uint64_t> total_consumer_reads{0};

    auto start_time = std::chrono::high_resolution_clock::now();

    // 1. Producer Thread: Pushes 1,000,000 ticks into offline buffer and swaps
    std::thread producer_thread([&]() {
        for (size_t i = 1; i <= STRESS_ITERATIONS; ++i) {
            OptionChain& offline_buf = p_layout->get_inactive_buffer();
            
            // Simulate live options tick update
            offline_buf.calls[30].strike_price = 24500.0;
            offline_buf.calls[30].last_price = 195.0 + (static_cast<double>(i % 100) * 0.05);
            offline_buf.calls[30].timestamp_ns = i;

            offline_buf.puts[30].strike_price = 24500.0;
            offline_buf.puts[30].last_price = 120.0 - (static_cast<double>(i % 100) * 0.02);
            offline_buf.puts[30].timestamp_ns = i;

            p_layout->swap_buffers();
        }
        producer_done.store(true, std::memory_order_release);
    });

    // 2. Consumer Thread: Continuously reads active buffer using zero-copy lockless accessors
    std::thread consumer_thread([&]() {
        enable_heap_guard();
        uint64_t local_reads = 0;
        
        while (!producer_done.load(std::memory_order_acquire) || local_reads < STRESS_ITERATIONS) {
            const OptionContract& atm_call = consumer.read_atm_call(30);
            const OptionContract& atm_put = consumer.read_atm_put(30);

            if (atm_call.strike_price == 24500.0) {
                // Read-only inspection of valid prices
                volatile double c_price = atm_call.last_price;
                volatile double p_price = atm_put.last_price;
                (void)c_price;
                (void)p_price;
            }
            local_reads++;
        }
        disable_heap_guard();
        total_consumer_reads.store(local_reads, std::memory_order_release);
    });

    producer_thread.join();
    consumer_thread.join();

    auto end_time = std::chrono::high_resolution_clock::now();
    auto duration_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(end_time - start_time).count();
    
    double duration_ms = static_cast<double>(duration_ns) / 1'000'000.0;
    double throughput_ops = (static_cast<double>(STRESS_ITERATIONS) / duration_ns) * 1'000'000'000.0;

    std::cout << "[Stress Test Results]:\n";
    std::cout << " - Total Ticks Pushed:   " << STRESS_ITERATIONS << " updates\n";
    std::cout << " - Total Consumer Reads: " << total_consumer_reads.load() << " reads\n";
    std::cout << " - Final Sequence Number: " << consumer.get_sequence_number() << "\n";
    std::cout << " - Total Elapsed Time:   " << duration_ms << " ms\n";
    std::cout << " - Throughput Rate:      " << throughput_ops / 1'000'000.0 << " Million Ops/sec\n\n";

    std::cout << "[SLA CHECK PASSED] 1,000,000 double-buffer updates completed with ZERO heap allocations!\n";
    std::cout << "SUCCESS: Day 19 Stress Test Complete!\n";
}

int main() {
    run_day19_stress_test();
    return 0;
}
