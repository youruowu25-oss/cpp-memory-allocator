#pragma once
#include <unistd.h>
#include <cstddef>
#include <sys/mman.h>
#include<vector>

class MemoryAllocator
{
private:
    /*static constexpr std::size_t POOL_SIZE = 1024;

    alignas(std::max_align_t)
    std::byte memoryPool[POOL_SIZE]{};//把这个1024个byte里的value都初始化为0*/

    struct Arena{
        std::size_t offset = 0;
        std::byte* memoryPool = 0;
        std::size_t arenaSize = 0;
    };

    std::size_t pageSizeBytes = 0;

    std::vector<Arena> arenas;


    struct BlockMetadata{ //takes 16 bytes
        std::size_t size;
        bool isfree;
    };

public:
    void* allocate(std::size_t bytes);
    void reset();
    void myFree(void* ptr);
    void* myCalloc(std::size_t count, std::size_t size);
    void* myRealloc(void* ptr, std::size_t newSize);
    
    MemoryAllocator();
    ~MemoryAllocator();
};
