#include <array>
#include <iostream>
#include <string_view>
#include <compiler_errors/channel.hpp>
#include <compiler_errors/serialization.hpp>

int main() {
    using namespace compiler_errors;
    constexpr int channel = validated_channel(3);
    std::cout << "Channel " << channel << '\n';

    const StatusMessage message{std::byte{42}};
    const auto show = [&](std::string_view name, auto serialize) {
        std::array<std::byte, 2> buffer{};
        const auto result = serialize(message, buffer);
        std::cout << name << " wrote " << result.bytes_written << " byte for message "
                  << result.id << ": " << std::to_integer<unsigned>(buffer[0]) << '\n';
    };
    show("Unconstrained template", unconstrained::serialize<StatusMessage>);
    show("Static assertion", asserted::serialize<StatusMessage>);
    show("Named concepts", constrained::serialize<StatusMessage>);
}
