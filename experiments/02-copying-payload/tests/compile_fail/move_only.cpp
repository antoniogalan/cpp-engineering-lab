#include <map>
#include <type_traits>

struct MoveOnlyPayload {
    int value = 0;
    MoveOnlyPayload() = default;
    MoveOnlyPayload(MoveOnlyPayload&&) = default;
    MoveOnlyPayload(const MoveOnlyPayload&) = delete;
};

static_assert(std::is_move_constructible_v<MoveOnlyPayload>);
static_assert(!std::is_copy_constructible_v<MoveOnlyPayload>);

int main() {
    std::map<int, MoveOnlyPayload> data;
    data.try_emplace(1);
#ifdef EXERCISE_INVALID_USE
    for (auto [id, payload] : data) {
#else
    for (auto& [id, payload] : data) {
#endif
        payload.value += id;
    }
}
