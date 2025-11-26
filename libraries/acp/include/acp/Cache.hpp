#ifndef ACP_CACHE_HPP
#define ACP_CACHE_HPP

#include <boost/intrusive/list.hpp>
#include <concepts>
#include <functional>
#include <iostream>
#include <unordered_map>

template <typename K>
concept CacheKey = requires(const K& k) {
    { k == k } -> std::convertible_to<bool>;
};

template <typename H, typename K>
concept KeyHash = requires(const H& h, const K& k) {
    { h(k) } -> std::convertible_to<std::size_t>;
};

template <typename Provider, typename Key>
concept ProvidesKey = requires(const Provider& p) {
    { p.get_key() } -> std::convertible_to<const Key&>;
};

template <CacheKey Key, ProvidesKey<Key> KeyProvider, typename Allocator, KeyHash<Key> KeyHash = std::hash<Key>>
class Cache {
public:
    using Hook = boost::intrusive::list_base_hook<boost::intrusive::link_mode<boost::intrusive::auto_unlink>>;

private:
    template <typename T>
    struct THooked: public T, public Hook {
        template <typename... Args>
        explicit THooked(Args&&... args) : T(std::forward<Args>(args)...) {}
        const KeyProvider& as_key_provider() const { return *this; }
    };

    struct Entry {
        Hook* hook_ptr;
        void* obj_ptr;
        const KeyProvider* key_ptr;
        bool is_priority;
        std::function<void(void*)> destroy;
    };

    using List = boost::intrusive::list<Hook, boost::intrusive::constant_time_size<false>>;

    List priority_list;
    List regular_list;
    std::unordered_map<Key, Entry, KeyHash> index_map;
    std::unordered_map<Hook*, Entry> hook_map;
    const std::size_t priority_capacity;
    const std::size_t regular_capacity;
    [[no_unique_address]] Allocator alloc;

    static const Key& get_key(const KeyProvider& obj) { return obj.get_key(); }

public:
    template <typename... AllocArgs>
    Cache(std::size_t cache_size, AllocArgs&&... alloc_args)
        : priority_capacity(cache_size), regular_capacity(cache_size), alloc(std::forward<AllocArgs>(alloc_args)...) {}

    ~Cache() { clear(); }

    void clear() {
        for (auto& [_, entry] : index_map) {
            entry.destroy(entry.obj_ptr);
        }
        index_map.clear();
        hook_map.clear();
        priority_list.clear();
        regular_list.clear();
    }

    template <std::derived_from<KeyProvider> T, typename... CtorArgs>
    T& get(const Key& key, CtorArgs&&... args) {
        auto it = index_map.find(key);
        if (it != index_map.end()) {
            Entry& e = it->second;
            Hook& h  = *e.hook_ptr;

            if (e.is_priority) {
                priority_list.erase(priority_list.iterator_to(h));
                priority_list.push_front(h);
            } else {
                regular_list.erase(regular_list.iterator_to(h));
                priority_list.push_front(h);
                e.is_priority = true;
                if (priority_list.size() > priority_capacity) {
                    demote_one();
                }
            }
            return *static_cast<T*>(e.obj_ptr);
        }

        if (index_map.size() >= priority_capacity + regular_capacity) {
            evict_one();
        }

        auto* obj = alloc.template create<THooked<T>>(key, std::forward<CtorArgs>(args)...);
        Hook& h   = *obj;
        regular_list.push_front(h);

        Entry entry{.hook_ptr    = &h,
                    .obj_ptr     = obj,
                    .key_ptr     = static_cast<const KeyProvider*>(obj),
                    .is_priority = false,
                    .destroy     = [this](void* vp) {
                        auto* p = static_cast<THooked<T>*>(vp);
                        alloc.template destroy<THooked<T>>(p);
                    }};

        index_map[key] = entry;
        hook_map[&h]   = entry;

        if (regular_list.size() > regular_capacity) {
            evict_one();
        }

        return *obj;
    }

    std::size_t size() const { return index_map.size(); }
    bool empty() const { return index_map.empty(); }

    friend std::ostream& operator<<(std::ostream& os, const Cache& c) {
        auto print_list = [&](const List& lst) {
            for (const auto& h : lst) {
                auto it = c.hook_map.find(const_cast<Hook*>(&h));
                if (it != c.hook_map.end()) {
                    const Entry& entry = it->second;
                    os << " " << get_key(*entry.key_ptr);
                }
            }
        };

        os << "Priority:";
        print_list(c.priority_list);
        os << "\nRegular:";
        print_list(c.regular_list);
        return os;
    }

private:
    void demote_one() {
        Hook& h = priority_list.back();
        auto it = hook_map.find(&h);
        if (it == hook_map.end())
            return;
        Entry& ent = it->second;

        priority_list.pop_back();
        regular_list.push_front(h);
        ent.is_priority = false;
    }

    void evict_one() {
        Hook& h = regular_list.back();
        auto it = hook_map.find(&h);
        if (it == hook_map.end())
            return;
        Entry& ent = it->second;

        Key k;
        for (const auto& [key, e] : index_map) {
            if (e.hook_ptr == &h) {
                k = key;
                break;
            }
        }

        regular_list.pop_back();
        ent.destroy(ent.obj_ptr);

        hook_map.erase(&h);
        index_map.erase(k);
    }
};

#endif  // ACP_CACHE_HPP