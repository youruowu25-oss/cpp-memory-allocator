
#include "MemoryAllocator.h"

#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <limits>
#include <random>
#include <vector>

// Test 1: 16-byte alignment
void testAlignment() {
    MemoryAllocator allocator;

    for (std::size_t size = 1; size <= 256; ++size) {
        void* p = allocator.allocate(size);
        assert(p != nullptr);

        auto address = reinterpret_cast<std::uintptr_t>(p);
        assert(address % 16 == 0);

        allocator.myFree(p);
    }

    std::cout << "[PASS] Alignment\n";
}

// Test 2: calloc zero initialization and overflow
void testCalloc() {
    MemoryAllocator allocator;

    auto* scores = static_cast<int*>(
        allocator.myCalloc(100, sizeof(int))
    );

    assert(scores != nullptr);

    for (int i = 0; i < 100; ++i) {
        assert(scores[i] == 0);
    }

    scores[0] = 90;
    scores[1] = 85;
    allocator.myFree(scores);

    // Reused memory must also be zeroed
    auto* again = static_cast<unsigned char*>(
        allocator.myCalloc(400, 1)
    );
    assert(again != nullptr);

    for (int i = 0; i < 400; ++i) {
        assert(again[i] == 0);
    }

    allocator.myFree(again);

    assert(allocator.myCalloc(0, 8) == nullptr);
    assert(allocator.myCalloc(8, 0) == nullptr);

    // Multiplication overflow
    const auto max = std::numeric_limits<std::size_t>::max();
    assert(allocator.myCalloc(max / 2 + 1, 2) == nullptr);

    std::cout << "[PASS] Calloc + Overflow\n";
}

// Test 3: realloc expansion, shrinking, nullptr
void testRealloc() {
    MemoryAllocator allocator;

    auto* scores = static_cast<int*>(
        allocator.allocate(3 * sizeof(int))
    );
    assert(scores != nullptr);

    scores[0] = 90;
    scores[1] = 85;
    scores[2] = 95;

    void* expanded = allocator.myRealloc(
        scores, 20 * sizeof(int)
    );
    assert(expanded != nullptr);

    scores = static_cast<int*>(expanded);

    assert(scores[0] == 90);
    assert(scores[1] == 85);
    assert(scores[2] == 95);

    void* shrunk = allocator.myRealloc(
        scores, 2 * sizeof(int)
    );
    assert(shrunk == scores);

    scores = static_cast<int*>(shrunk);
    assert(scores[0] == 90);
    assert(scores[1] == 85);

    allocator.myFree(scores);

    void* p = allocator.myRealloc(nullptr, 64);
    assert(p != nullptr);

    assert(allocator.myRealloc(p, 0) == nullptr);

    std::cout << "[PASS] Realloc\n";
}

// Test 4: freed block reuse
void testReuse() {
    MemoryAllocator allocator;

    void* a = allocator.allocate(64);
    void* guard = allocator.allocate(64);
    assert(a && guard);

    allocator.myFree(a);

    void* reused = allocator.allocate(64);
    assert(reused == a);

    allocator.myFree(reused);
    allocator.myFree(guard);

    std::cout << "[PASS] Block Reuse\n";
}

// Test 5: coalescing adjacent blocks
void testCoalescing() {
    MemoryAllocator allocator;

    void* a = allocator.allocate(32);
    void* b = allocator.allocate(64);
    void* c = allocator.allocate(48);
    void* guard = allocator.allocate(160);

    assert(a && b && c && guard);

    allocator.myFree(a);
    allocator.myFree(b);
    allocator.myFree(c);

    // 32 + 64 + 48 + reclaimed headers
    // should fit a 160-byte request
    void* merged = allocator.allocate(160);

    assert(merged == a);

    allocator.myFree(merged);
    allocator.myFree(guard);

    std::cout << "[PASS] Coalescing\n";
}

// Test 6: multiple arenas
void testMultiArena() {
    MemoryAllocator allocator;

    constexpr std::size_t bytes = 8000;
    void* a = allocator.allocate(bytes);
    void* b = allocator.allocate(bytes);
    void* c = allocator.allocate(bytes);

    assert(a && b && c);
    assert(a != b && b != c && a != c);

    std::memset(a, 0x11, bytes);
    std::memset(b, 0x22, bytes);
    std::memset(c, 0x33, bytes);

    auto* pa = static_cast<unsigned char*>(a);
    auto* pb = static_cast<unsigned char*>(b);
    auto* pc = static_cast<unsigned char*>(c);

    for (std::size_t i = 0; i < bytes; ++i) {
        assert(pa[i] == 0x11);
        assert(pb[i] == 0x22);
        assert(pc[i] == 0x33);
    }

    allocator.myFree(a);
    allocator.myFree(b);
    allocator.myFree(c);

    std::cout << "[PASS] Multi-Arena\n";
}

// Test 7: randomized allocation/free stress test
void testStress() {
    MemoryAllocator allocator;

    struct Allocation {
        unsigned char* ptr;
        std::size_t size;
        unsigned char pattern;
    };

    std::vector<Allocation> live;
    std::mt19937 rng(2026);  // Reproducible test
    std::uniform_int_distribution<int> sizeDist(1, 512);

    auto verify = [](const Allocation& a) {
        for (std::size_t i = 0; i < a.size; ++i) {
            assert(a.ptr[i] == a.pattern);
        }
    };

    for (int step = 0; step < 5000; ++step) {
        bool doFree = !live.empty() &&
            (live.size() >= 128 || rng() % 2 == 0);

        if (doFree) {
            std::size_t index = rng() % live.size();

            verify(live[index]);
            allocator.myFree(live[index].ptr);

            live[index] = live.back();
            live.pop_back();
        } else {
            std::size_t size = sizeDist(rng);
            auto* ptr = static_cast<unsigned char*>(
                allocator.allocate(size)
            );

            assert(ptr != nullptr);

            unsigned char pattern =
                static_cast<unsigned char>((step % 251) + 1);

            std::memset(ptr, pattern, size);
            live.push_back({ptr, size, pattern});
        }

        // Verify all still-live allocations
        for (const auto& a : live) {
            verify(a);
        }
    }

    for (const auto& a : live) {
        verify(a);
        allocator.myFree(a.ptr);
    }

    std::cout << "[PASS] Random Stress Test\n";
}

int main() {
    testAlignment();
    testCalloc();
    testRealloc();
    testReuse();
    testCoalescing();
    testMultiArena();
    testStress();

    std::cout << "\nALL FINAL TESTS PASSED\n";
    return 0;
}
