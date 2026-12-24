# C++ Memory Allocator

A custom user-space memory allocator built in **C++17**, implementing dynamic memory allocation and reuse using OS-backed memory arenas.

This project explores low-level memory management, pointer arithmetic, memory alignment, free-list traversal, and allocation strategies commonly studied in systems programming.

## Features

- **Memory Allocation APIs:** Custom `allocate()`, `myFree()`, `myCalloc()`, and `myRealloc()` functions.
- **16-Byte Alignment:** Aligns allocated payloads to 16-byte boundaries.
- **Implicit Free List:** Traverses block metadata to locate available memory.
- **First-Fit Allocation:** Reuses the first free block with sufficient capacity.
- **Block Splitting:** Divides larger free blocks to reduce wasted space.
- **Block Coalescing:** Merges adjacent free blocks to improve memory reuse.
- **Multi-Arena Management:** Dynamically acquires additional memory through `mmap()` when existing arenas lack capacity.
- **Memory Mapping:** Uses `mmap()` and `munmap()` to acquire and release OS-backed memory.
- **Overflow Protection:** Checks multiplication overflow in `myCalloc()`.

## Architecture

The allocator manages memory through two layers:

**1. Arena Management**

An Arena represents a contiguous region of virtual memory acquired from the operating system using `mmap()`.

Each Arena tracks:

- `memoryPool`: Starting address of the mapped region.
- `arenaSize`: Total capacity of the region.
- `offset`: Number of bytes already partitioned into blocks.

When existing arenas cannot satisfy an allocation request, the allocator creates another page-sized or page-aligned Arena.

**2. Block Management**

Each allocation uses a metadata header followed by its payload:

```text
+---------------------+----------------------+
|    BlockMetadata    |     User Payload     |
+---------------------+----------------------+
| size                | User-accessible      |
| isfree              | allocated memory     |
+---------------------+----------------------+
```

The allocator uses an implicit free list, advancing through block headers using each block's stored payload size.

Allocation follows three stages:

1. Search existing blocks for a reusable free block.
2. Allocate from unused space within an existing Arena.
3. Request a new Arena using `mmap()` if necessary.

When a block is freed, adjacent free blocks can be coalesced for subsequent reuse.

## Project Structure

```text
MemoryAllocator/
├── MemoryAllocator.h
├── MemoryAllocator.cpp
├── main.cpp
├── tests/
│   ├── allocator_final_test.cpp
│   └── mmap_test.cpp
├── README.md
└── .gitignore
```

- `MemoryAllocator.h`: Class definitions and public API.
- `MemoryAllocator.cpp`: Allocation algorithms and Arena management.
- `main.cpp`: Student score management demo using the allocator.
- `tests/allocator_final_test.cpp`: Functional and stress tests.
- `tests/mmap_test.cpp`: Standalone OS memory-mapping test.

## Build and Run

**Requirements:** C++17-compatible compiler and a POSIX environment supporting `mmap()`.

Tested on macOS using Clang.

### Run the Demo

```bash
clang++ -std=c++17 -Wall -Wextra -g \
main.cpp MemoryAllocator.cpp -o allocator_demo

./allocator_demo
```

Expected application output:

```text
Initial scores: 90 85 95
Updated scores: 90 85 95 88 92
Additional buffer allocated successfully
```

The allocator may also print Arena creation and release messages.

### Run the Tests

```bash
clang++ -std=c++17 -Wall -Wextra -g -I. \
tests/allocator_final_test.cpp MemoryAllocator.cpp \
-o allocator_final_test

./allocator_final_test
```

The final test suite covers:

1. 16-byte memory alignment.
2. `myCalloc()` zero initialization and multiplication overflow.
3. `myRealloc()` expansion, shrinking, and data preservation.
4. Freed-block reuse.
5. Adjacent block coalescing.
6. Multi-Arena allocation.
7. Randomized allocation/free stress testing.

Expected final result:

```text
ALL FINAL TESTS PASSED
```

### Run with UndefinedBehaviorSanitizer

```bash
clang++ -std=c++17 -Wall -Wextra -g \
-fsanitize=undefined -fno-sanitize-recover=all -I. \
tests/allocator_final_test.cpp MemoryAllocator.cpp \
-o allocator_ubsan

./allocator_ubsan
```

The test suite has also been run successfully with UndefinedBehaviorSanitizer on macOS. This does not guarantee the absence of all memory-safety errors.

## Design Decisions

**Why use `mmap()`?**

Using `mmap()` allows the allocator to acquire virtual memory from the OS and manage allocations within those regions independently of the standard `malloc()` API.

**Why use an implicit free list?**

An implicit free list provides a straightforward way to implement allocation, reuse, splitting, and coalescing while keeping metadata close to each block.

Its main limitation is that first-fit searches may need to traverse allocated blocks as well as free blocks.

**Why separate `myFree()` from `munmap()`?**

`myFree()` marks an individual allocation as available for reuse, while `munmap()` releases an entire mapped Arena. Keeping these operations separate allows multiple blocks to share an Arena without invalidating unrelated allocations.

## Limitations

This project is an educational user-space allocator rather than a production replacement for the standard C/C++ memory allocator.

Potential improvements include:

- Explicit free lists and alternative allocation strategies.
- More comprehensive invalid-pointer and double-free detection.
- Expanded allocation-failure and boundary-condition testing.
- Performance benchmarks measuring allocation throughput and fragmentation.
- Thread safety and synchronization.

## Technologies

**C++17 · POSIX `mmap()` / `munmap()` · Memory Management · Pointer Arithmetic · Data Structures · Systems Programming**