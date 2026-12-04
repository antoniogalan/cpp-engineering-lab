#include <units_in_types/domain.hpp>
void accept_price(units_in_types::Price) {}
int main() {
#ifdef EXERCISE_INVALID_USE
    accept_price(units_in_types::Quantity{3});
#else
    accept_price(units_in_types::Price{3});
#endif
}
