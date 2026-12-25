#pragma once

#include <array>
#include <cstddef>
#include <map>
#include <unordered_map>
#include <utility>
#include <vector>

namespace copying_payload {

struct ConstructionCounts {
    std::size_t copies = 0;
    std::size_t moves = 0;
};

struct Payload {
    inline static ConstructionCounts counts{};
    int value;

    explicit Payload(int value) : value(value) {}
    Payload(const Payload& other) : value(other.value) { ++counts.copies; }
    Payload(Payload&& other) noexcept : value(other.value) { ++counts.moves; }
    Payload& operator=(const Payload&) = default;
    Payload& operator=(Payload&&) = default;
};

using Ordered = std::map<int, Payload>;
using Unordered = std::unordered_map<int, Payload>;
using Sequence = std::vector<std::pair<int, Payload>>;

struct Observation {
    ConstructionCounts constructions;
    int sum;
};

template<class Container>
std::array<Observation, 5> observe_bindings(Container& data) {
    std::array<Observation, 5> observations{};
    int sum = 0;
    const auto observe = [&sum](int id, const Payload& payload) {
        sum += id + payload.value;
    };
    const auto record = [&sum, &observations](std::size_t index) {
        observations[index] = {Payload::counts, sum};
        Payload::counts = {};
        sum = 0;
    };

    Payload::counts = {};
    for (auto [id, payload] : data) { observe(id, payload); }
    record(0);
    for (const auto [id, payload] : data) { observe(id, payload); }
    record(1);
    for (auto& [id, payload] : data) { observe(id, payload); }
    record(2);
    for (const auto& [id, payload] : data) { observe(id, payload); }
    record(3);
    for (auto&& [id, payload] : data) { observe(id, payload); }
    record(4);
    return observations;
}

}  // namespace copying_payload
