#include <chrono>
#include <iostream>
#include <units_in_types/domain.hpp>

int main() {
    const int timeout_seconds = 2;
    const int latency_milliseconds = 500;
    std::cout << "Mixed integers: " << timeout_seconds + latency_milliseconds << '\n';
    const auto total = std::chrono::seconds{2} + std::chrono::milliseconds{500};
    std::cout << "Typed duration: " << total.count() << " ms\n";
    const units_in_types::Price price{1250};
    std::cout << "Price in minor units: " << price.minor_units << '\n';
}
