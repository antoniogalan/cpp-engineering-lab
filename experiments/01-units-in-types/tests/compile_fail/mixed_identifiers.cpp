#include <units_in_types/domain.hpp>
void accept_order(units_in_types::OrderId) {}
int main() {
#ifdef EXERCISE_INVALID_USE
    accept_order(units_in_types::TradeId{42});
#else
    accept_order(units_in_types::OrderId{42});
#endif
}
