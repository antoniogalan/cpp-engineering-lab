#include <chrono>
int main() {
#ifdef EXERCISE_INVALID_USE
    std::chrono::seconds duration = std::chrono::milliseconds{1500};
#else
    std::chrono::milliseconds duration = std::chrono::seconds{1};
#endif
    (void)duration;
}
