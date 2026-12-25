#include <array>
#include <iostream>
#include <compiler_errors/serialization.hpp>

using namespace compiler_errors;

struct ConvertibleMessage {
    int id() const { return 7; }
    unsigned char serialize(Buffer buffer) const {
        buffer.front() = std::byte{42};
        return 1;
    }
};

int failures = 0;

template<class Message>
void check_serialization(const char* variant, const Message& message, auto serialize) {
    std::array buffer{std::byte{0}, std::byte{99}};
    const auto result = serialize(message, buffer);
    if (result.id != 7 || result.bytes_written != 1 ||
        buffer != std::array{std::byte{42}, std::byte{99}}) {
        std::cerr << variant << " returned the wrong receipt or wrote the wrong bytes\n";
        ++failures;
    }
}

template<class Message>
void check_all(const Message& message) {
    check_serialization("Unconstrained", message, unconstrained::serialize<Message>);
    check_serialization("Static assertion", message, asserted::serialize<Message>);
    check_serialization("Named concepts", message, constrained::serialize<Message>);
}

int main() {
    check_all(StatusMessage{std::byte{42}});
    check_all(ConvertibleMessage{});
    return failures == 0 ? 0 : 1;
}
