#include <units_in_types/domain.hpp>
int main() {
#ifdef EXERCISE_INVALID_USE
    units_in_types::Price price = 100;
#else
    units_in_types::Price price{100};
#endif
    (void)price;
}
