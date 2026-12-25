#include <iostream>
#include <copying_payload/payload.hpp>

int main() {
    copying_payload::Ordered data;
    data.try_emplace(1, 10);
    data.try_emplace(2, 20);
    const auto callback = [&data](int id) { data.erase(id); };
    for (auto [id, payload] : data) {
        callback(id);
        std::cout << payload.value << '\n';
        // The range-for increments the erased node's iterator.
    }
}
