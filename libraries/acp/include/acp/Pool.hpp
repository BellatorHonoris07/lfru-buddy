#ifndef ACP_POOL_HPP
#define ACP_POOL_HPP

#include <cstddef>
#include <unordered_map>
#include <vector>

class PoolAllocator {
public:
    explicit PoolAllocator(std::size_t minP, std::size_t maxP);
    ~PoolAllocator();

    void* allocate(std::size_t n);
    void deallocate(void const* ptr);

protected:
    void* get_pool_start() const { return m_pool_start; }
    std::size_t get_pool_size() const { return std::size_t(1) << m_max_order; }

private:
    static std::size_t order_from_size(std::size_t size);

    const std::size_t m_min_order;
    const std::size_t m_max_order;
    const std::size_t m_levels;

    void* m_pool_start;
    std::vector<std::vector<std::size_t>> m_free_offsets;
    std::unordered_map<std::size_t, std::size_t> m_block_sizes;
};

#endif  // ACP_POOL_HPP
