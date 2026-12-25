#include <concepts>

namespace constrained_example {

constexpr int route(...) { return 0; }

template<class T>
    requires std::integral<T>
constexpr int route(T) { return 1; }

}  // namespace constrained_example

namespace asserted_example {

constexpr int route(...) { return 0; }

template<class T>
constexpr int route(T) {
    static_assert(std::integral<T>, "route requires an integral argument");
    return 1;
}

}  // namespace asserted_example

static_assert(constrained_example::route(1) == 1);
static_assert(constrained_example::route(1.0) == 0);

#ifdef EXERCISE_INVALID_USE
static_assert(asserted_example::route(1.0) == 1);
#else
static_assert(asserted_example::route(1) == 1);
#endif
