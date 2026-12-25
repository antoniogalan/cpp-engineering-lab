#include <algorithm>
#include <iostream>
#include <copying_payload/payload.hpp>

int main() {
    copying_payload::Sequence data;
    data.emplace_back(1, copying_payload::Payload{10});
    data.emplace_back(2, copying_payload::Payload{20});
    const auto callback = [&data](int id) {
        const auto it = std::find_if(data.begin(), data.end(),
                                     [id](const auto& entry) { return entry.first == id; });
        if (it != data.end()) {
            data.erase(it);
        }
    };
    for (auto [id, payload] : data) {
        callback(id);
        std::cout << payload.value << '\n';
        // Erase invalidates the current iterator and the saved past-the-end iterator.
    }
}
