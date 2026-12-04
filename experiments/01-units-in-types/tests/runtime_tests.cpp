#include <chrono>
#include <iostream>
#include <type_traits>
#include <units_in_types/domain.hpp>

using namespace units_in_types;
static_assert(!std::is_convertible_v<int, Price>);
static_assert(!std::is_convertible_v<Price, std::int64_t>);
static_assert(!std::is_constructible_v<OrderId, TradeId>);

int main() {
    int failures = 0;
    const auto check = [&failures](bool passed, const char* message) {
        if (!passed) { std::cerr << message << '\n'; ++failures; }
    };
    const int seconds = 2;
    const int milliseconds = 500;
    check(seconds + milliseconds == 502, "Raw integers silently mix units");
    const auto total = std::chrono::seconds{seconds} + std::chrono::milliseconds{milliseconds};
    check(total == std::chrono::milliseconds{2500}, "Duration addition preserves units");
    check(std::chrono::duration_cast<std::chrono::seconds>(total).count() == 2,
          "Explicit conversion truncates fractional seconds");
    check(Price{1250}.minor_units == 1250, "Price retains minor units");
    check(Quantity{3}.value == 3, "Quantity retains its value");
    check(OrderId{42}.value == 42 && TradeId{43}.value == 43, "Identifiers retain values");
    return failures == 0 ? 0 : 1;
}
