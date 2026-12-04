# Units belong in types, not variable names

## The problem

`timeout_seconds = 2` and `latency_milliseconds = 500` are still ordinary
integers. Adding them produces 502: names cannot enforce a unit convention.
The runnable example prints that mistake beside the correct typed result.

`std::chrono::seconds{2} + std::chrono::milliseconds{500}` produces a duration
of 2500 milliseconds. Mixing compatible duration units is valid: chrono selects
a common representation. Implicitly converting integral milliseconds into
seconds is rejected because precision could be lost. `duration_cast<seconds>`
makes truncation explicit: 2500 milliseconds becomes 2 seconds.

## Concrete domain types

`domain.hpp` defines independent `Price`, `Quantity`, `OrderId` and `TradeId`
wrappers. Constructors are explicit, representations are public, and no implicit
unwrapping or domain arithmetic is provided. A function accepting `Price` cannot
accidentally receive `Quantity`; one accepting `OrderId` cannot receive `TradeId`.
Deliberately extracting a representation and constructing another type remains
possible.

Price uses signed 64-bit minor units under a single-currency convention. These
wrappers prevent mixing types; they do not guarantee valid values, prevent
overflow, or ensure monetary consistency. They do not encode currency, scale,
positive quantities, valid identifiers or external business rules. Public values
can also be mutated. Production validation is outside this experiment's scope.

## Evidence

Runtime checks remain enabled with `NDEBUG` and cover raw integer mixing,
chrono addition, explicit truncation and stored domain values. Compile-time
traits also check selected conversion restrictions.

Four negative fixtures demonstrate rejected duration conversion, Quantity passed
as Price, implicit Price construction and TradeId passed as OrderId. Every
fixture has a positive-control branch and a single intentionally invalid use.
See the repository README for build commands and test mechanics.

## Earlier language versions

Chrono durations, `duration_cast`, explicit constructors and these concrete
wrappers work in C++11. The tests use C++17 `_v` type-trait aliases; older code
can use `::value` instead (and supply a message to C++11 `static_assert`). This
repository consistently builds as C++20. No C++20-only domain technique or
generic strong-type library is required.
