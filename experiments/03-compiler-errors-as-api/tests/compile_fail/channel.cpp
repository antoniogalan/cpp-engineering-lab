#include <compiler_errors/channel.hpp>

#ifdef EXERCISE_INVALID_USE
constexpr int configured_channel = compiler_errors::validated_channel(0);
#else
constexpr int configured_channel = compiler_errors::validated_channel(3);
static_assert(configured_channel == 3);
#endif
