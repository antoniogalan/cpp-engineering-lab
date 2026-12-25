#include <array>
#include <compiler_errors/serialization.hpp>

using namespace compiler_errors;

struct MissingIdentifier {
    std::size_t serialize(Buffer) const { return 0; }
};

struct MissingSerializer {
    MessageId id() const { return 7; }
};

struct IncompatibleBuffer {
    MessageId id() const { return 7; }
    std::size_t serialize(std::span<const int>) const { return 0; }
};

struct IncorrectReturn {
    MessageId id() const { return 7; }
    void serialize(Buffer) const {}
};

struct MutableSerializer {
    MessageId id() const { return 7; }
    std::size_t serialize(Buffer buffer) { return buffer.size(); }
};

static_assert(!IdentifiedMessage<MissingIdentifier> && BufferWritableMessage<MissingIdentifier>);
static_assert(IdentifiedMessage<MissingSerializer> && !BufferWritableMessage<MissingSerializer>);
static_assert(IdentifiedMessage<IncompatibleBuffer> && !BufferWritableMessage<IncompatibleBuffer>);
static_assert(IdentifiedMessage<IncorrectReturn> && !BufferWritableMessage<IncorrectReturn>);
static_assert(IdentifiedMessage<MutableSerializer> && !BufferWritableMessage<MutableSerializer>);

// Each target changes only the message type passed to the selected API.
#if MESSAGE_CASE == 0
using Message = StatusMessage;
#elif MESSAGE_CASE == 1
using Message = MissingIdentifier;
#elif MESSAGE_CASE == 2
using Message = MissingSerializer;
#elif MESSAGE_CASE == 3
using Message = IncompatibleBuffer;
#elif MESSAGE_CASE == 4
using Message = IncorrectReturn;
#elif MESSAGE_CASE == 5
using Message = MutableSerializer;
#else
#error Unknown message case
#endif

SerializationResult exercise_message() {
    std::array<std::byte, 1> buffer{};
    const Message message{};
    return SERIALIZER::serialize(message, buffer);
}
