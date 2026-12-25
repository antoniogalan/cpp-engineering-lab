#include <algorithm>
#include <iostream>
#include <vector>
#include <copying_payload/payload.hpp>
#include <copying_payload/visits.hpp>

using namespace copying_payload;

int failures = 0;

void check(bool passed, const char* message) {
    if (!passed) {
        std::cerr << message << '\n';
        ++failures;
    }
}

template<class Container>
void test_bindings(Container& data) {
    const auto observations = observe_bindings(data);
    for (std::size_t i = 0; i < observations.size(); ++i) {
        const auto& [counts, sum] = observations[i];
        check(counts.copies == (i < 2 ? data.size() : 0), "Unexpected copy count");
        check(counts.moves == 0, "A binding moved a payload");
        check(sum == 66, "A binding read unexpected key or payload values");
    }
}

template<class Container>
void test_controlled_erase(Container& data) {
    auto visited = erase_odd_keys(data);
    std::sort(visited.begin(), visited.end());
    check(visited == std::vector{1, 2, 3}, "Controlled erase must visit every original key once");
    check(data.size() == 1 && data.begin()->first == 2 && data.begin()->second.value == 20,
          "Controlled erase must leave only key 2 with its original payload");
}

template<class Map>
Map two_entries() {
    Map data;
    data.try_emplace(1, 10);
    data.try_emplace(2, 20);
    return data;
}

template<class Map>
void test_deferred_changes() {
    auto data = two_entries<Map>();
    std::vector<int> visited;
    visit_with_deferred_changes(data, [&](int id, const Payload& payload, DeferredChanges& changes) {
        if (visited.empty()) {
            changes.erase(id);
            changes.erase(3 - id);
            changes.insert(3, 300);
            changes.erase(3);
            changes.insert(3, 30);
        }
        visited.push_back(id);
        check(data.contains(1) && data.contains(2) && !data.contains(3),
              "Deferred requests must be invisible during every callback");
        check(payload.value == id * 10, "Deferred traversal must see the original payload");
    });
    std::sort(visited.begin(), visited.end());
    check(visited == std::vector{1, 2}, "Deferred traversal must visit both initial keys once");
    check(data.size() == 1 && data.contains(3) && data.at(3).value == 30,
          "Deferred requests must apply in order after the last callback");
}

template<class Map>
void test_snapshots() {
    auto original = two_entries<Map>();
    std::vector<int> visited;
    const auto mutate_original = [&](int id, const Payload& payload) {
        if (visited.empty()) {
            original.erase(id);
            original.erase(3 - id);
            original.try_emplace(3, 30);
        }
        visited.push_back(id);
        check(original.size() == 1 && original.contains(3) && original.at(3).value == 30,
              "Snapshot callback changes must be immediately visible in the original");
        check(payload.value == id * 10, "Snapshot payload must survive erasure of the original");
    };

    Payload::counts = {};
    visit_owned_snapshot(original, mutate_original);
    std::sort(visited.begin(), visited.end());
    check(visited == std::vector{1, 2}, "Owned snapshot must visit both initial entries once");
    check(Payload::counts.copies == 2, "Owned snapshot must copy both original payloads");
    check(original.size() == 1 && original.contains(3) && original.at(3).value == 30,
          "Owned snapshot must leave the callback's edits in the original");

    original = two_entries<Map>();
    visited.clear();
    Payload::counts = {};
    visit_key_snapshot(original, mutate_original);
    check(visited.size() == 1 && (visited.front() == 1 || visited.front() == 2),
          "Key snapshot must skip both the erased pending key and the new key");
    check(Payload::counts.copies == 1, "Key snapshot must copy only the visited payload");
    check(original.size() == 1 && original.contains(3) && original.at(3).value == 30,
          "Key snapshot must leave the callback's edits in the original");

    original = two_entries<Map>();
    visited.clear();
    visit_key_snapshot(original, [&](int id, const Payload& payload) {
        if (visited.empty()) {
            original.erase(3 - id);
            original.try_emplace(3 - id, 99);
            check(payload.value == id * 10, "First key must observe its original value");
        } else {
            check(payload.value == 99, "A reinserted pending key must expose its replacement");
        }
        visited.push_back(id);
    });
    std::sort(visited.begin(), visited.end());
    check(visited == std::vector{1, 2}, "Key identity must visit the replacement exactly once");
    check(original.size() == 2 && original.contains(1) && original.contains(2) &&
          ((original.at(1).value == 99 && original.at(2).value == 20) ||
           (original.at(1).value == 10 && original.at(2).value == 99)),
          "Key identity scenario must leave the replacement and the first entry");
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
    test_bindings(ordered);
    test_bindings(unordered);
    test_bindings(sequence);
    test_controlled_erase(ordered);
    test_controlled_erase(unordered);
    test_controlled_erase(sequence);
    test_deferred_changes<Ordered>();
    test_deferred_changes<Unordered>();
    test_snapshots<Ordered>();
    test_snapshots<Unordered>();
    return failures == 0 ? 0 : 1;
}
