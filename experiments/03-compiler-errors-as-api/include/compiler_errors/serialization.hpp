#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <span>
#include <type_traits>

namespace compiler_errors {

using MessageId = std::uint16_t;
using Buffer = std::span<std::byte>;

struct SerializationResult {
    MessageId id;
    std::size_t bytes_written;
};

namespace detail {

template<class From, class To>
concept ImplicitlyConvertibleTo = std::is_convertible_v<From, To>;

}  // namespace detail

template<class Message>
concept IdentifiedMessage = requires(const Message& message) {
    { message.id() } -> detail::ImplicitlyConvertibleTo<MessageId>;
};

template<class Message>
concept BufferWritableMessage = requires(const Message& message, Buffer& buffer) {
    { message.serialize(buffer) } -> detail::ImplicitlyConvertibleTo<std::size_t>;
};

namespace unconstrained {

template<class Message>
SerializationResult serialize(const Message& message, Buffer buffer) {
    const MessageId id = message.id();
    const std::size_t bytes_written = message.serialize(buffer);
    return {id, bytes_written};
}

}  // namespace unconstrained

namespace asserted {

template<class Message>
SerializationResult serialize(const Message& message, Buffer buffer) {
    if constexpr (!IdentifiedMessage<Message>) {
        static_assert(IdentifiedMessage<Message>,
                      "Message id() must be callable on const and return a MessageId-compatible value");
    } else if constexpr (!requires { message.serialize(buffer); }) {
        static_assert(requires { message.serialize(buffer); },
                      "Message serialize(buffer) must be callable on const with a writable byte span");
    } else if constexpr (!BufferWritableMessage<Message>) {
        static_assert(BufferWritableMessage<Message>,
                      "Message serialize(buffer) must return a byte count convertible to std::size_t");
    } else {
        return unconstrained::serialize(message, buffer);
    }
    return {};  // Every branch that reaches here has a failing assertion.
}

}  // namespace asserted

namespace constrained {

template<class Message>
    requires IdentifiedMessage<Message> && BufferWritableMessage<Message>
SerializationResult serialize(const Message& message, Buffer buffer) {
    return unconstrained::serialize(message, buffer);
}

}  // namespace constrained

// The example message expects a buffer with space for at least one byte.
struct StatusMessage {
    std::byte status;

    constexpr MessageId id() const { return 7; }
    std::size_t serialize(Buffer buffer) const {
        buffer.front() = status;
        return 1;
    }
};

}  // namespace compiler_errors
