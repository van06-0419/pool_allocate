#include <cassert>
#include <iostream>
#include <map>
#include <numeric>
#include "my_list.hpp"
#include "pool_allocator.hpp"

int main() {
    // growth: 10 single allocations with N = 4 -> 3 chunks
    pool_allocator<int, 4> a;
    int* p[10];
    for (int i = 0; i < 10; ++i) p[i] = a.allocate(1);
    assert(a.resource()->chunk_count() == 3);
    // request bigger than N reserves an extra chunk
    int* big = a.allocate(9);
    assert(a.resource()->chunk_count() == 4);
    // element-wise deallocation + reuse of the freed slot
    a.deallocate(p[3], 1);
    assert(a.allocate(1) == p[3]);
    (void)big;

    // equality / rebind
    pool_allocator<double, 4> b(a);
    assert(b == a);
    pool_allocator<int, 4> c;
    assert(c != a);

    // my_list with std::allocator and with the pool
    my_list<int, pool_allocator<int, 3>> l;
    assert(l.empty());
    for (int i = 0; i < 100; ++i) l.push_back(i);
    assert(l.size() == 100);
    assert(std::accumulate(l.begin(), l.end(), 0) == 4950);
    auto l2 = l;                 // copy
    auto l3 = std::move(l2);     // move
    assert(l3.size() == 100 && l2.empty());

    my_list<int> s;
    s.push_back(1);
    assert(*s.cbegin() == 1);

    // std::map with the pool
    std::map<int, int, std::less<int>, pool_allocator<std::pair<const int, int>, 10>> m;
    for (int i = 0; i < 1000; ++i) m[i] = i;
    for (int i = 0; i < 1000; i += 2) m.erase(i);
    assert(m.size() == 500);
    std::cout << "all tests passed\n";
}
