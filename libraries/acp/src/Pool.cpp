#include "acp/Pool.hpp"

#include <algorithm>
#include <cstdlib>

PoolAllocator::PoolAllocator(const std::size_t minP, const std::size_t maxP)
    : m_min_order(minP), m_max_order(maxP), m_levels(maxP - minP + 1), m_pool_start(nullptr), m_free_offsets(m_levels) {
    std::size_t pool_size = std::size_t(1) << m_max_order;
    m_pool_start          = operator new(pool_size);
    if (!m_pool_start) {
        throw std::bad_alloc();
    }
    m_free_offsets[m_levels - 1].push_back(0);
}

PoolAllocator::~PoolAllocator() {
    operator delete(m_pool_start);
}

void* PoolAllocator::allocate(std::size_t n) {
    std::size_t k = order_from_size(n);
    if (k < m_min_order)
        k = m_min_order;
    if (k > m_max_order)
        throw std::bad_alloc();

    std::size_t level = k - m_min_order;
    std::size_t j     = level;
    while (j < m_levels && m_free_offsets[j].empty()) {
        j++;
    }
    if (j == m_levels) {
        throw std::bad_alloc();
    }

    std::size_t offset = m_free_offsets[j].back();
    m_free_offsets[j].pop_back();

    while (j > level) {
        j--;
        std::size_t split_size = std::size_t(1) << (m_min_order + j);
        m_free_offsets[j].push_back(offset + split_size);
    }

    m_block_sizes[offset] = k;
    return static_cast<char*>(m_pool_start) + offset;
}

void PoolAllocator::deallocate(void const* ptr) {
    if (!ptr)
        return;

    std::size_t offset = static_cast<const char*>(ptr) - static_cast<const char*>(m_pool_start);

    auto it = m_block_sizes.find(offset);
    if (it == m_block_sizes.end()) {
        return;
    }
    std::size_t k = it->second;
    m_block_sizes.erase(it);

    std::size_t level = k - m_min_order;

    while (k < m_max_order) {
        std::size_t block_size = std::size_t(1) << k;
        std::size_t buddy_off  = offset ^ block_size;

        auto& vec = m_free_offsets[level];
        auto pos  = std::find(vec.begin(), vec.end(), buddy_off);
        if (pos == vec.end()) {
            break;
        }

        vec.erase(pos);
        if (buddy_off < offset) {
            offset = buddy_off;
        }
        k++;
        level++;
    }

    m_free_offsets[level].push_back(offset);
}

std::size_t PoolAllocator::order_from_size(std::size_t size) {
    std::size_t k     = 0;
    std::size_t block = 1;
    while (block < size) {
        block <<= 1;
        k++;
    }
    return k;
}
