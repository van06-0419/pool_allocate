#pragma once
// Singly linked list parametrised by an allocator.
// Operations: add an element (push_back/emplace_back), one-direction traversal,
// size(), empty(), clear(), begin()/end() and friends.
#include <cstddef>
#include <iterator>
#include <memory>
#include <utility>


template <class T, class Alloc = std::allocator<T>>
class my_list {
    struct node {
        T value;
        node* next;
        template <class... A>
        explicit node(A&&... a) : value(std::forward<A>(a)...), next(nullptr) {}
    };
    using node_alloc = typename std::allocator_traits<Alloc>::template rebind_alloc<node>;
    using traits = std::allocator_traits<node_alloc>;

    template <class U>
    class basic_iterator {
    public:
        using iterator_category = std::forward_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = U*;
        using reference = U&;

        basic_iterator() = default;
        template <class V, class = std::enable_if_t<std::is_same<const V, U>::value>>
        basic_iterator(const basic_iterator<V>& o) : n_(o.n_) {}

        reference operator*() const { return n_->value; }
        pointer operator->() const { return &n_->value; }
        basic_iterator& operator++() { n_ = n_->next; return *this; }
        basic_iterator operator++(int) { auto t = *this; n_ = n_->next; return t; }
        friend bool operator==(const basic_iterator& a, const basic_iterator& b) { return a.n_ == b.n_; }
        friend bool operator!=(const basic_iterator& a, const basic_iterator& b) { return a.n_ != b.n_; }

    private:
        friend class my_list;
        template <class> friend class basic_iterator;
        explicit basic_iterator(node* n) : n_(n) {}
        node* n_ = nullptr;
    };

public:
    using value_type = T;
    using allocator_type = Alloc;
    using size_type = std::size_t;
    using reference = T&;
    using const_reference = const T&;
    using iterator = basic_iterator<T>;
    using const_iterator = basic_iterator<const T>;

    my_list() = default;
    explicit my_list(const Alloc& a) : alloc_(a) {}

    my_list(const my_list& o)
        : alloc_(traits::select_on_container_copy_construction(o.alloc_)) {
        for (const_iterator it = o.begin(); it != o.end(); ++it)
            push_back(*it);
    }
    my_list(my_list&& o) noexcept
        : alloc_(std::move(o.alloc_)), head_(o.head_), tail_(o.tail_), size_(o.size_) {
        o.head_ = o.tail_ = nullptr;
        o.size_ = 0;
    }
    my_list& operator=(const my_list& o) {
        if (this != &o) {
            my_list tmp(o);          // elements are copied with *our* allocator
            clear();
            move_elements_from(tmp);
        }
        return *this;
    }
    my_list& operator=(my_list&& o) {
        if (this == &o) return *this;
        clear();
        if (traits::propagate_on_container_move_assignment::value || alloc_ == o.alloc_) {
            if (traits::propagate_on_container_move_assignment::value) alloc_ = std::move(o.alloc_);
            move_elements_from(o);
        } else {
            for (iterator it = o.begin(); it != o.end(); ++it)
                push_back(std::move(*it));
            o.clear();
        }
        return *this;
    }
    ~my_list() { clear(); }

    void push_back(const T& v) { emplace_back(v); }
    void push_back(T&& v) { emplace_back(std::move(v)); }

    template <class... A>
    reference emplace_back(A&&... a) {
        node* n = traits::allocate(alloc_, 1);
        try {
            traits::construct(alloc_, n, std::forward<A>(a)...);
        } catch (...) {
            traits::deallocate(alloc_, n, 1);
            throw;
        }
        if (tail_) tail_->next = n; else head_ = n;
        tail_ = n;
        ++size_;
        return n->value;
    }

    void clear() noexcept {
        while (head_) {
            node* next = head_->next;
            traits::destroy(alloc_, head_);
            traits::deallocate(alloc_, head_, 1);
            head_ = next;
        }
        tail_ = nullptr;
        size_ = 0;
    }

    size_type size() const noexcept { return size_; }
    bool empty() const noexcept { return size_ == 0; }
    allocator_type get_allocator() const { return allocator_type(alloc_); }

    iterator begin() noexcept { return iterator(head_); }
    iterator end() noexcept { return iterator(nullptr); }
    const_iterator begin() const noexcept { return const_iterator(head_); }
    const_iterator end() const noexcept { return const_iterator(nullptr); }
    const_iterator cbegin() const noexcept { return begin(); }
    const_iterator cend() const noexcept { return end(); }

private:
    void move_elements_from(my_list& o) noexcept {
        head_ = o.head_; tail_ = o.tail_; size_ = o.size_;
        o.head_ = o.tail_ = nullptr; o.size_ = 0;
    }

    node_alloc alloc_;
    node* head_ = nullptr;
    node* tail_ = nullptr;
    size_type size_ = 0;
};

