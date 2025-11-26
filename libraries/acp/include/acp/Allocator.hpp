#ifndef ACP_ALLOCATOR_HPP
#define ACP_ALLOCATOR_HPP

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <utility>

#include "acp/Pool.hpp"

class AllocatorWithPool: private PoolAllocator {
public:
    AllocatorWithPool(std::size_t const minP, std::size_t const maxP);

    void *allocate(std::size_t bytes);

    void deallocate(void *ptr);

    template <class T, class... Args>
    T *create(Args &&...args) {
        void *raw = allocate(sizeof(T));
        std::memset(raw, 0, sizeof(T));
        return new (raw) T(std::forward<Args>(args)...);
    }

    template <class T>
    void destroy(void *ptr) {
        if (!ptr)
            return;
        static_cast<T *>(ptr)->~T();
        deallocate(ptr);
    }
};

#endif  // ACP_ALLOCATOR_HPP