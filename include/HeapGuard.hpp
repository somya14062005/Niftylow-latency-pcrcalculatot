#ifndef HEAP_GUARD_HPP
#define HEAP_GUARD_HPP

#include <cstdlib>
#include <iostream>
#include <atomic>
#include <new>

inline std::atomic<bool> g_heap_allocation_forbidden{false};

inline void enable_heap_guard() {
    g_heap_allocation_forbidden.store(true, std::memory_order_relaxed);
}

inline void disable_heap_guard() {
    g_heap_allocation_forbidden.store(false, std::memory_order_relaxed);
}

inline void* operator new(std::size_t size) {
    if (g_heap_allocation_forbidden.load(std::memory_order_relaxed)) {
        std::cerr << "\n[CRITICAL ERROR] FATAL: Illegal heap allocation detected! (" 
                  << size << " bytes)\n";
        std::abort();
    }
    void* ptr = std::malloc(size);
    if (!ptr) throw std::bad_alloc();
    return ptr;
}

inline void operator delete(void* ptr) noexcept {
    std::free(ptr);
}

inline void operator delete(void* ptr, std::size_t) noexcept {
    std::free(ptr);
}

#endif // HEAP_GUARD_HPP
