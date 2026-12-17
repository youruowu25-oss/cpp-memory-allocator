#include "MemoryAllocator.h"
#include<iostream>
#include<new>
#include <cstddef>
#include <sys/mman.h>
#include <cassert>
#include<cstring>

void* MemoryAllocator::myCalloc(std::size_t count, std::size_t size){

    if(count == 0 || size == 0){
        return nullptr;
    }

    if(count > SIZE_MAX/size){
        return nullptr;
    }

    std::size_t totalBytes = count * size;

    void* ptr = allocate(totalBytes);

    if(ptr == nullptr){
        return nullptr;
    }

    std::memset(ptr, 0 , totalBytes);

    return ptr;

}

void* MemoryAllocator::myRealloc(void* ptr, std::size_t newSize){

    if(ptr == nullptr){// point to nohing likeno old block so just allocate new one
        return allocate(newSize);
    }

    if(newSize == 0){//user ask for 0 bytes, case like they dont use this memory anymore so free it 

        myFree(ptr);
        return nullptr;
    }

    std::byte* payload = static_cast<std::byte*>(ptr);

    BlockMetadata* header = reinterpret_cast<BlockMetadata*>(payload - sizeof(BlockMetadata)); 

    std::size_t oldSize = header->size;

    if(newSize <= oldSize){
        return ptr;
    }

    void* newPtr = allocate(newSize);

    if(newPtr == nullptr){
        return nullptr;
    }

    std::memcpy(newPtr, ptr, oldSize);

    myFree(ptr);

    return newPtr;
}

void* MemoryAllocator::allocate(std::size_t bytes)
{

    if(bytes == 0){// Step 1: Validate the requested size

        return nullptr;
    }
    std::size_t alignedBytes = ((bytes+15)/16)*16;
    
    std::size_t totalBlockSize = sizeof(BlockMetadata) + alignedBytes;


    for(Arena& arena : arenas){//遍历all the arenas

        //reuse block
        BlockMetadata* current = reinterpret_cast<BlockMetadata*>(arena.memoryPool);// current point to the header of the current block

        constexpr std::size_t miniBlocksize = 16;

        std::byte* headerAddress = arena.memoryPool + arena.offset;// point to beginning of header of the new block,memoryPool point to first ele in the array

        while(reinterpret_cast<std::byte*>(current) < headerAddress){//check the avaliability of the block before unallocated block

            if(current->size >= alignedBytes && current->isfree){// find a free block

                if(current->size - alignedBytes >= miniBlocksize + sizeof(BlockMetadata)){//determine if the free block can be split

                    std::byte* newHeaderAddress = reinterpret_cast<std::byte*>(current) + sizeof(BlockMetadata) + alignedBytes;

                    BlockMetadata* newHeader = reinterpret_cast<BlockMetadata*>(newHeaderAddress);

                    newHeader->size = current->size - alignedBytes - sizeof(BlockMetadata);//determine how much memory left after allocate the splitted block
                    newHeader->isfree = true;

                    current->size = alignedBytes;
                    current->isfree = false;
                }
                current->isfree = false;//return entire block and update condition
                return reinterpret_cast<std::byte*>(current) + sizeof(BlockMetadata);
            }
            std::byte* nextAddress = reinterpret_cast<std::byte*>(current) + current->size + sizeof(BlockMetadata);

            current = reinterpret_cast<BlockMetadata*>(nextAddress);
        }
    }

    for(Arena& arena : arenas){

        std::size_t remaining = arena.arenaSize - arena.offset;

        if(totalBlockSize <= remaining){ // make sure the no unsigined overflow
            
            std::byte* headerAddress = arena.memoryPool + arena.offset;//find the begining of the block
            new (headerAddress) BlockMetadata{alignedBytes,false};

            std::byte* payload = headerAddress + sizeof(BlockMetadata);

            arena.offset += totalBlockSize;

            return payload;

        }
    }
    //if reach here means no more created header to allocate means request more arena
        
        Arena newArena;

        newArena.arenaSize = ((totalBlockSize + pageSizeBytes - 1 ) / pageSizeBytes) * pageSizeBytes;

        void* ptr = mmap(
            nullptr,
            newArena.arenaSize,
            PROT_READ | PROT_WRITE,
            MAP_PRIVATE | MAP_ANON,
            -1,
            0
        );

        newArena.memoryPool = static_cast<std::byte*>(ptr);

        std::byte* headerAddress = newArena.memoryPool + newArena.offset;

        new (headerAddress) BlockMetadata{alignedBytes, false};
        std::byte* payload = headerAddress + sizeof(BlockMetadata);

        newArena.offset += totalBlockSize;

        std::cout << "New arena created: " << newArena.arenaSize << "Bytes\n";

        arenas.push_back(newArena);

        return payload;

}

void MemoryAllocator::myFree(void* ptr){ // so myFree can access private object in MemoryAllocator

    for(Arena& arena : arenas){
        if(ptr == nullptr){
            return;
        } 
        //ptr stores the starting address of the requested payload

        std::byte* currentAddress = reinterpret_cast<std::byte*>(ptr) - sizeof(BlockMetadata);

        BlockMetadata* current = reinterpret_cast<BlockMetadata*>(currentAddress);

        current->isfree = true;

        std::byte* nextAddress = reinterpret_cast<std::byte*>(current) + current->size + sizeof(BlockMetadata);

        BlockMetadata* nextHeader = reinterpret_cast<BlockMetadata*>(nextAddress);


        std::byte* usedEnd = arena.memoryPool + arena.offset;


        while(nextAddress < usedEnd && static_cast<std::size_t>(usedEnd - nextAddress) >= sizeof(BlockMetadata) && nextHeader->isfree){

            current->size += sizeof(BlockMetadata) + nextHeader->size;

            nextAddress = reinterpret_cast<std::byte*>(current) + current->size + sizeof(BlockMetadata);

            nextHeader = reinterpret_cast<BlockMetadata*>(nextAddress);
        }
        BlockMetadata* previous = nullptr;

        BlockMetadata* scan = reinterpret_cast<BlockMetadata*>(arena.memoryPool); //starting from the beginning

        while(scan != current && reinterpret_cast<std::byte*>(scan) < usedEnd){

            if(static_cast<std::size_t>(usedEnd - reinterpret_cast<std::byte*>(scan)) < sizeof(BlockMetadata)){
                return;//not enough for metadata
            }

            std::byte* nextAddress = reinterpret_cast<std::byte*>(scan) +scan->size +sizeof(BlockMetadata);
            previous = scan;
            scan = reinterpret_cast<BlockMetadata*>(nextAddress);
        
        }

        if(scan == current && previous != nullptr && previous->isfree){
            previous->size += sizeof(BlockMetadata) + current->size;
            current = previous;
        }

    }
}

void MemoryAllocator::reset()
{
    for(Arena& arena : arenas){
        arena.offset = 0;
    }
}

//Constructor
MemoryAllocator::MemoryAllocator(){

    Arena firstArena;

    long pageSize = sysconf(_SC_PAGESIZE);// check the page size from the os system

    if(pageSize == -1){
        std::cerr << "Failed to get page size\n";
    }

    pageSizeBytes = static_cast<std::size_t>(pageSize);

    std::cout << "The page size is: " << pageSize << '\n';

    void* ptr = mmap(// use mmap to reqest pageSize memory of reflection and return the begin address to ptr
        nullptr,
        static_cast<std::size_t>(pageSize),
        PROT_READ | PROT_WRITE,//flags allows system to read and write when user request the memory
        MAP_PRIVATE | MAP_ANON,//create the virtual mapping
        -1,
        0
    );

    firstArena.memoryPool = static_cast<std::byte*>(ptr);
    firstArena.arenaSize = static_cast<std::size_t>(pageSize);

    arenas.push_back(firstArena);

    if(ptr == MAP_FAILED){
        std::cerr << "map failed\n"; 
    }
}

MemoryAllocator::~MemoryAllocator() {
    for(std::size_t i = 0; i < arenas.size(); i++){
        
        if (arenas[i].memoryPool != nullptr) {
        munmap(arenas[i].memoryPool, arenas[i].arenaSize);

         std::cout << "Unmapping Arena: "
          << arenas[i].memoryPool
          << ", size: "
          << arenas[i].arenaSize
          << '\n';

        int result = munmap(arenas[i].memoryPool, arenas[i].arenaSize);
        assert(result == 0);
        }
    }
}