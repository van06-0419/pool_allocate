#include <iostream>
#include <map>

#include "my_list.hpp"
#include "pool_allocator.hpp"

static int factorial(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

int main() {
    // 1-2: std::map with the default allocator, 10 elements {i, i!}
    std::map<int, int> m1;
    for (int i = 0; i < 10; ++i) m1[i] = factorial(i);

    // 3-4: std::map with the new allocator limited to 10 elements per chunk
    using pair_t = std::pair<const int, int>;
    std::map<int, int, std::less<int>, pool_allocator<pair_t, 10>> m2;
    for (int i = 0; i < 10; ++i) m2[i] = factorial(i);

    // 5: print all values of the map with the custom allocator
    for (std::map<int, int, std::less<int>, pool_allocator<pair_t, 10>>::iterator it = m2.begin();
         it != m2.end(); ++it) {
        std::cout << it->first << ' ' << it->second << '\n';
    }

    // 6-7: custom container with the default allocator, 0..9
    my_list<int> l1;
    for (int i = 0; i < 10; ++i) l1.push_back(i);

    // 8-9: custom container with the new allocator limited to 10 elements
    my_list<int, pool_allocator<int, 10>> l2;
    for (int i = 0; i < 10; ++i) l2.push_back(i);

    // 10: print all values of the custom container
    for (my_list<int, pool_allocator<int, 10>>::iterator it = l2.begin();
         it != l2.end(); ++it) {
        std::cout << *it << '\n';
    }
    return 0;
}
