#pragma once

#include <vector>

namespace copying_payload {

template<class Container>
std::vector<int> erase_odd_keys(Container& data) {
    std::vector<int> visited;
    for (auto it = data.begin(); it != data.end();) {
        const int id = it->first;
        visited.push_back(id);
        if (id % 2 != 0) {
            it = data.erase(it);
        } else {
            ++it;
        }
    }
    return visited;
}

class DeferredChanges {
public:
    void erase(int id) { requests.push_back({Operation::erase, id, 0}); }
    void insert(int id, int value) { requests.push_back({Operation::insert, id, value}); }

    template<class Map>
    void apply(Map& data) const {
        for (const auto& request : requests) {
            if (request.operation == Operation::erase) {
                data.erase(request.id);
            } else {
                data.try_emplace(request.id, request.value);
            }
        }
    }

private:
    enum class Operation { erase, insert };
    struct Request {
        Operation operation;
        int id;
        int value;
    };
    std::vector<Request> requests;
};

template<class Map, class Callback>
void visit_with_deferred_changes(Map& data, Callback callback) {
    DeferredChanges changes;
    for (const auto& [id, payload] : data) {
        callback(id, payload, changes);
    }
    changes.apply(data);
}

template<class Map, class Callback>
void visit_owned_snapshot(const Map& data, Callback callback) {
    const Map snapshot = data;
    for (const auto& [id, payload] : snapshot) {
        callback(id, payload);
    }
}

template<class Map, class Callback>
void visit_key_snapshot(const Map& data, Callback callback) {
    std::vector<typename Map::key_type> keys;
    keys.reserve(data.size());
    for (const auto& entry : data) {
        keys.push_back(entry.first);
    }
    for (const auto& id : keys) {
        if (const auto it = data.find(id); it != data.end()) {
            const auto payload = it->second;
            callback(id, payload);
        }
    }
}

}  // namespace copying_payload
