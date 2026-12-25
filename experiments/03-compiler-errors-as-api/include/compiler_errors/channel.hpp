#pragma once

namespace compiler_errors {

consteval int validated_channel(int channel) {
    if (channel < 1 || channel > 15) {
        throw "Channel must be in [1, 15]";
    }
    return channel;
}

}  // namespace compiler_errors
