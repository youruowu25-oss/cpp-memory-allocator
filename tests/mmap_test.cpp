#include <sys/mman.h>
#include <unistd.h>
#include <cstddef>
#include<iostream>
#include <cassert> 

int main(){

    long pageSize = sysconf(_SC_PAGESIZE);// check the page size from the os system

    if(pageSize == -1){
        std::cerr << "Failed to get page size\n";
        return 1;
    }

    std::cout << pageSize << "\n";

    void* ptr = mmap(// use mmap to reqest pageSize memory of reflection and return the begin address to ptr
        nullptr,
        static_cast<std::size_t>(pageSize),
        PROT_READ | PROT_WRITE,//flags allows system to read and write when user request the memory
        MAP_PRIVATE | MAP_ANON,//create the virtual mapping
        -1,
        0
    );

    if(ptr == MAP_FAILED){
        std::cerr << "map failed\n"; 
        return 1;
    }

    int* p = static_cast<int*>(ptr);
    *p = 42;

    assert(*p == 42);

    int result = munmap(ptr, static_cast<std::size_t>(pageSize));//release mapping start from ptr b/c its point from begin

    assert(result == 0); //b/c munmap return 0 if release sucssess -1 if error


    return 0;
}


