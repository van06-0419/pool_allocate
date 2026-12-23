#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>
#include <vector>


class slot_pool {
public:
    slot_pool(std::size_t slot_size, std::size_t align, std::size_t chunk_slots)
        : slot_size_(slot_size), align_(align), chunk_slots_(chunk_slots) {}

    slot_pool(const slot_pool&) = delete;
    slot_pool& operator=(const slot_pool&) = delete;

    ~slot_pool() {
        for (std::size_t ci = 0; ci < chunks_.size(); ++ci)
            ::operator delete(chunks_[ci].mem, std::align_val_t(align_));
    }

    void* allocate(std::size_t n) {
        for (std::size_t ci = 0; ci < chunks_.size(); ++ci) {
            chunk& c = chunks_[ci];
            if (c.slots - c.used_count < n) continue;
            std::size_t run = 0;
            for (std::size_t i = 0; i < c.slots; ++i) {
                if (c.used[i]) {
                    run = 0;
                } else {
                    run = run + 1;
                }
                if (run == n) {
                    std::size_t first = i + 1 - n;
                    for (std::size_t k = first; k <= i; ++k) c.used[k] = 1;
                    c.used_count += n;
                    return c.mem + first * slot_size_;
                }
            }
        }

        std::size_t slots = chunk_slots_;
        if (n > chunk_slots_) {
            slots = n;
        }
        
        chunk c;
        c.mem = static_cast<unsigned char*>(
            ::operator new(slots * slot_size_, std::align_val_t(align_)));
        c.slots = slots;
        try {
            c.used.assign(slots, 0);
            chunks_.push_back(std::move(c));
        } catch (...) {
            ::operator delete(c.mem, std::align_val_t(align_));
            throw;
        }
        chunk& nc = chunks_.back();
        for (std::size_t k = 0; k < n; ++k) nc.used[k] = 1;
        nc.used_count = n;
        return nc.mem;
    }

    void deallocate(void* p, std::size_t n) noexcept {
        auto* b = static_cast<unsigned char*>(p);
        for (std::size_t ci = 0; ci < chunks_.size(); ++ci) {
            chunk& c = chunks_[ci];
            if (b >= c.mem && b < c.mem + c.slots * slot_size_) {
                std::size_t first = static_cast<std::size_t>(b - c.mem) / slot_size_;
                for (std::size_t k = first; k < first + n; ++k) c.used[k] = 0;
                c.used_count -= n;
                return;
            }
        }
    }

    std::size_t chunk_count() const noexcept { return chunks_.size(); }

private:
    struct chunk {
        unsigned char* mem = nullptr;
        std::size_t slots = 0;
        std::size_t used_count = 0;
        std::vector<unsigned char> used;
    };
    std::size_t slot_size_, align_, chunk_slots_;
    std::vector<chunk> chunks_;
};

class pool_resource {
public:
    explicit pool_resource(std::size_t chunk_slots) : chunk_slots_(chunk_slots) {}

    void* allocate(std::size_t size, std::size_t align, std::size_t n) {
        return sub(size, align).allocate(n);
    }
    void deallocate(void* p, std::size_t size, std::size_t align, std::size_t n) noexcept {
        sub(size, align).deallocate(p, n);
    }
    std::size_t chunk_count() const {
        std::size_t s = 0;
        for (auto it = pools_.begin(); it != pools_.end(); ++it)
            s += it->second->chunk_count();
        return s;
    }

private:
    slot_pool& sub(std::size_t size, std::size_t align) {
        auto key = std::make_pair(size, align);
        auto it = pools_.find(key);
        if (it == pools_.end())
            it = pools_.emplace(key, std::make_unique<slot_pool>(size, align, chunk_slots_)).first;
        return *it->second;
    }
    std::size_t chunk_slots_;
    std::map<std::pair<std::size_t, std::size_t>, std::unique_ptr<slot_pool>> pools_;
};


template <class T, std::size_t N = 10>
class pool_allocator {
    static_assert(N > 0, "chunk size must be positive");

public:
    using value_type = T;
    using pointer = T*;
    using const_pointer = const T*;
    using reference = T&;
    using const_reference = const T&;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using propagate_on_container_copy_assignment = std::true_type;
    using propagate_on_container_move_assignment = std::true_type;
    using propagate_on_container_swap = std::true_type;

    template <class U>
    struct rebind { using other = pool_allocator<U, N>; };

    pool_allocator() : res_(std::make_shared<pool_resource>(N)) {}

    template <class U>
    pool_allocator(const pool_allocator<U, N>& o) noexcept : res_(o.resource()) {}

    T* allocate(std::size_t n) {
        if (n == 0) n = 1;
        return static_cast<T*>(res_->allocate(sizeof(T), alignof(T), n));
    }

    void deallocate(T* p, std::size_t n) noexcept {
        if (n == 0) n = 1;
        res_->deallocate(p, sizeof(T), alignof(T), n);
    }

    // placement new: constructs the object only, no allocation
    template <class U, class... Args>
    void construct(U* p, Args&&... args) {
        ::new (static_cast<void*>(p)) U(std::forward<Args>(args)...);
    }

    // calls the destructor only, no deallocation
    template <class U>
    void destroy(U* p) {
        p->~U();
    }

    const std::shared_ptr<pool_resource>& resource() const noexcept { return res_; }

private:
    std::shared_ptr<pool_resource> res_;
};

template <class T, class U, std::size_t N>
bool operator==(const pool_allocator<T, N>& a, const pool_allocator<U, N>& b) noexcept {
    return a.resource() == b.resource();
}
template <class T, class U, std::size_t N>
bool operator!=(const pool_allocator<T, N>& a, const pool_allocator<U, N>& b) noexcept {
    return !(a == b);
}

