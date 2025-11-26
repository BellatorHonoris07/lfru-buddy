#include "acp/Allocator.hpp"

AllocatorWithPool::AllocatorWithPool(const std::size_t minP, const std::size_t maxP) : PoolAllocator(minP, maxP) {}

void* AllocatorWithPool::allocate(std::size_t bytes) {
    try {
        return PoolAllocator::allocate(bytes);
    } catch (std::bad_alloc&) {
        return operator new(bytes);
    }
}

void AllocatorWithPool::deallocate(void* ptr) {
    const auto uptr = reinterpret_cast<std::uintptr_t>(ptr);
    const auto base = reinterpret_cast<std::uintptr_t>(get_pool_start());
    if (const auto size = get_pool_size(); uptr >= base && uptr < base + size) {
        PoolAllocator::deallocate(ptr);
    } else {
        operator delete(ptr);
    }
}