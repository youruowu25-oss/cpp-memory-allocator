#include "MemoryAllocator.h"
#include <iostream>

int main() {

    MemoryAllocator allocator;

    // 1. Allocate memory for 3 students, initialized to zero
    int* scores = static_cast<int*>(
        allocator.myCalloc(3, sizeof(int))
    );

    if (scores == nullptr) {
        std::cerr << "Initial allocation failed\n";
        return 1;
    }

    scores[0] = 90;
    scores[1] = 85;
    scores[2] = 95;

    std::cout << "Initial scores: ";

    for (int i = 0; i < 3; ++i) {
        std::cout << scores[i] << " ";
    }

    std::cout << '\n';

    // 2. Expand memory to hold 5 students
    void* temp = allocator.myRealloc(
        scores, 5 * sizeof(int)
    );

    if (temp == nullptr) {
        std::cerr << "Reallocation failed\n";
        allocator.myFree(scores);
        return 1;
    }

    scores = static_cast<int*>(temp);

    // Original scores are preserved
    scores[3] = 88;
    scores[4] = 92;

    std::cout << "Updated scores: ";

    for (int i = 0; i < 5; ++i) {
        std::cout << scores[i] << " ";
    }

    std::cout << '\n';

    // 3. Free memory after use
    allocator.myFree(scores);
    scores = nullptr;

    // 4. Demonstrate memory reuse
    void* buffer = allocator.allocate(32);

    if (buffer == nullptr) {
        std::cerr << "Buffer allocation failed\n";
        return 1;
    }

    std::cout << "Additional buffer allocated successfully\n";

    allocator.myFree(buffer);

    return 0;
}