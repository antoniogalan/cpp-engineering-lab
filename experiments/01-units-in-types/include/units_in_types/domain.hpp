#pragma once

#include <cstdint>

namespace units_in_types {

struct Price {
    std::int64_t minor_units;
    explicit constexpr Price(std::int64_t value) : minor_units(value) {}
};

struct Quantity {
    std::int64_t value;
    explicit constexpr Quantity(std::int64_t value_) : value(value_) {}
};

struct OrderId {
    std::uint64_t value;
    explicit constexpr OrderId(std::uint64_t value_) : value(value_) {}
};

struct TradeId {
    std::uint64_t value;
    explicit constexpr TradeId(std::uint64_t value_) : value(value_) {}
};

} // namespace units_in_types
