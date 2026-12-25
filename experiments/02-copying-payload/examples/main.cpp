#include <array>
#include <iostream>
#include <string_view>
#include <copying_payload/payload.hpp>
#include <copying_payload/visits.hpp>

using namespace copying_payload;

template<class Container>
void print_counts(std::string_view name, Container& data) {
    constexpr std::array forms{"auto", "const auto", "auto&", "const auto&", "auto&&"};
    std::cout << name << '\n';
    const auto observations = observe_bindings(data);
    for (std::size_t i = 0; i < forms.size(); ++i) {
        const auto counts = observations[i].constructions;
        std::cout << "  " << forms[i] << " [id, payload]: " << counts.copies
                  << " copies, " << counts.moves << " moves\n";
    }
}

int main() {
    Ordered ordered;
    Unordered unordered;
    Sequence sequence;
    for (int id : {1, 2, 3}) {
        ordered.try_emplace(id, id * 10);
        unordered.try_emplace(id, id * 10);
        sequence.emplace_back(id, Payload{id * 10});
    }
    print_counts("std::map", ordered);
    print_counts("std::unordered_map", unordered);
    print_counts("std::vector<std::pair<int, Payload>>", sequence);

    std::cout << "\nKey snapshot over std::map\n";
    visit_key_snapshot(ordered, [&](int id, const Payload& payload) {
        if (id == 1) {
            ordered.erase(id);
            ordered.erase(2);
            ordered.try_emplace(4, 40);
        }
        std::cout << "  visited " << id << " with payload " << payload.value << '\n';
    });
    std::cout << "  final keys";
    for (const auto& entry : ordered) { std::cout << ' ' << entry.first; }
    std::cout << '\n';
}
