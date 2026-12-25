# Compiler errors are part of your API

## Question

How does the design of a generic API affect where compilation fails and what
the caller learns from the diagnostic? The experiment compares an
unconstrained template, a template with domain-specific assertions, and a
template constrained by named concepts. They serialize the same valid messages.

## Serialization contract

Each `serialize(const Message& message, Buffer buffer)` takes a mutable byte
span (`Buffer = std::span<std::byte>`) by value and returns a
`SerializationResult` with `id` and `bytes_written`.

- `message.id()` must be a valid call on a const message with a result
  implicitly convertible to `MessageId` (`std::uint16_t`).
- `message.serialize(buffer)` must be a valid call on a const message with a
  writable byte span as an lvalue argument. Its result must be implicitly
  convertible to `std::size_t`. A member accepting the span by value meets
  this requirement.
- The caller supplies enough writable space for the message. The serializer
  writes into that span and reports the number of bytes written. The example
  writes one status byte and returns its identifier separately. Buffer sizing
  and protocol rules are outside the experiment.

The concepts check call expressions and conversions. They cannot establish
that a message produces the right bytes, obeys the bounds of the span, or
reports an accurate count. Runtime tests verify the receipt and buffer for the
example messages, including one whose return types need implicit conversion.

## API designs and overload selection

| Design | Where the requirement is enforced | What the caller can learn |
| --- | --- | --- |
| Unconstrained template | The selected function body uses both operations directly. Instantiating that body exposes any ill-formed expression. | The compiler can identify the failed operation or conversion. The instantiation trace connects it to the caller. |
| `static_assert` | Safe requirements are evaluated in the selected function body. An `if constexpr` chain chooses one assertion and discards the serialization path on failure. | The library names the expected operation, access or return type in its own words. |
| Named concepts | A `requires` clause checks `IdentifiedMessage` and `BufferWritableMessage` when overload viability is determined. A viable specialization uses the same implementation as the other designs. | The compiler can report which candidate was rejected and which requirement failed. |

Every design is tested with a valid control and five separate invalid message
types. They omit `id()`, omit `serialize`, accept an incompatible span, return
`void`, or expose `serialize` only on a mutable object, respectively.

In [the overload fixture](tests/compile_fail/overload.cpp), `route(1)` selects
the template in both designs. With `1.0`, the constrained template is removed
from the viable candidates, so the ellipsis fallback returns `0`. The version
with a body assertion selects the template for `double` and then rejects the
call during instantiation. Constraints affect viability. Errors elsewhere,
including in the body of a viable specialization, can still be hard errors.

## Diagnostics observed

The excerpts below come from GCC 15.2.0 and Ubuntu Clang 21.1.8 (6ubuntu1)
on Linux. CMake invoked `/usr/bin/c++` and `/usr/bin/clang++` with
`-std=c++20 -g -c` in Debug and `-std=c++20 -O3 -DNDEBUG -c` in Release,
plus the same experiment include directory, fixture definitions and Ninja
dependency tracking flags. The excerpts are from Debug logs with absolute
paths and unrelated output omitted.

### GCC 15.2.0

For `MissingIdentifier`, the unconstrained template reported the primary error
at the use of `message.id()` in the library body. The instantiation trace
pointed to the caller in `message.cpp`. The primary message tells the caller
which member is missing.

```text
message.cpp:55:33:   required from here
serialization.hpp:40:34: error: ‘const struct MissingIdentifier’ has no member named ‘id’
```

The assertion placed its primary error at the assertion in the header and
stated what to implement. GCC also reported that `message.id()` was invalid.

```text
message.cpp:55:33:   required from here
serialization.hpp:52:23: error: static assertion failed: Message id() must be callable on const and return a MessageId-compatible value
serialization.hpp:28:17: note: the required expression ‘message.id()’ is invalid
```

The constrained version put the primary error at the call. The candidate and
constraint notes supplied the cause. The last note shown here identifies the
operation to add, and the candidate declaration ties it to `IdentifiedMessage`.

```text
message.cpp:55:33: error: no matching function for call to ‘serialize(const Message&, std::array<std::byte, 1>&)’
serialization.hpp:72:21: note: constraints not satisfied
serialization.hpp:28:17: note: the required expression ‘message.id()’ is invalid
```

For the constrained `IncorrectReturn` case, the primary message was also
`no matching function for call`. The note changed to
`‘message.serialize(buffer)’ does not satisfy return-type-requirement`,
which directs the caller to the result type. For the unconstrained mutable-only
case, the primary message said that passing `const MutableSerializer` as
`this` discards qualifiers, and a note pointed to the mutable member declaration.

### Clang 21.1.8

For `MissingIdentifier`, Clang also placed the unconstrained error in the
library body and traced it back to the call.

```text
serialization.hpp:40:34: error: no member named 'id' in 'MissingIdentifier'
message.cpp:55:24: note: in instantiation of function template specialization 'compiler_errors::unconstrained::serialize<MissingIdentifier>' requested here
```

The assertion kept the library's message as the primary error. Clang named
the failed concept and spelled out why the expression was invalid.

```text
serialization.hpp:52:23: error: static assertion failed: Message id() must be callable on const and return a MessageId-compatible value
serialization.hpp:52:23: note: because 'MissingIdentifier' does not satisfy 'IdentifiedMessage'
serialization.hpp:28:15: note: because 'message.id()' would be invalid: no member named 'id' in 'MissingIdentifier'
```

The constrained version issued its primary error at the call. Its notes
connected the rejected candidate to the concept and the missing member.

```text
message.cpp:55:12: error: no matching function for call to 'serialize'
serialization.hpp:72:21: note: candidate template ignored: constraints not satisfied [with Message = Message]
serialization.hpp:71:14: note: because 'MissingIdentifier' does not satisfy 'IdentifiedMessage'
serialization.hpp:28:15: note: because 'message.id()' would be invalid: no member named 'id' in 'MissingIdentifier'
```

For the constrained `IncorrectReturn` case, Clang named the failed conversion
in a note: `because type constraint 'detail::ImplicitlyConvertibleTo<void, std::size_t>' was not satisfied:`.
This identifies both the actual result and the expected count type.

All three designs rejected the invalid examples. The operation, required
signature and location of the relevant source matter when deciding how to
repair the call. In these examples an assertion can give a direct instruction,
and concepts also change the overload set. The compiler controls the primary
location, how it presents the notes, and how much detail it shows.

## Value validation with `consteval`

`validated_channel(3)` yields a constant expression. The invalid
`validated_channel(0)` takes a branch that evaluates a `throw` expression.
C++20 constant evaluation rejects that path, so the immediate invocation
cannot produce a constant expression. There is no runtime exception from this
call. The diagnostic is compiler-dependent. GCC pointed to the `throw` in the
header and gave the rejected value in the expansion trace.

```text
channel.cpp:4:70:   in ‘constexpr’ expansion of ‘compiler_errors::validated_channel(0)’
channel.hpp:7:9: error: expression ‘<throw-expression>’ is not a constant expression
```

Clang reported the failed initializer and the failed immediate invocation at
the call site. A note pointed to the `throw` in the header.

```text
channel.cpp:4:36: error: call to consteval function 'compiler_errors::validated_channel' is not a constant expression
channel.hpp:7:9: note: subexpression not valid in a constant expression
channel.cpp:4:36: note: in call to 'validated_channel(0)'
```

`static_assert(channel >= 1 && channel <= 15)` inside the function would
require its condition to be a constant expression at the assertion. The
ordinary function parameter has a value during evaluation of an invocation.
Making the function `consteval` requires constant evaluation of immediate
invocations and does not make that parameter usable directly in a
`static_assert`. Putting an unconditional assertion in a regular `if`
would still check the assertion. The example uses a value-dependent branch
with `throw`.

## Future direction

Barry Revzin's P2758R6, *Emitting messages at compile time*, proposes facilities
in `<debugging>` for compile-time messages, warnings and errors. The proposed
`std::consteval_error_str(tag, msg)` would stop evaluation and let a library
supply a diagnostic message when it rejects a value during required constant
evaluation. That motivation applies to the channel example, where the
diagnostic currently comes from the failed evaluation of a `throw`. R6 is a
proposal. This experiment uses only C++20 and has no dependency on these
facilities or their prototype implementations. The formatted counterparts are
proposed separately in P4364R0. [P2758R6](https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2026/p2758r6.html)

## Build and reproduce

Run from the repository root with CMake, Ninja and a C++20 compiler:

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
./build/debug/experiments/03-compiler-errors-as-api/compiler_errors_example

cmake --preset release
cmake --build --preset release
ctest --preset release
```

To reproduce the three missing-identifier diagnostics and view their logs:

```sh
ctest --preset debug -R 'compiler_errors[.]compile_fail[.].*[.]missing_id$'
cat build/debug/compiler_errors_*_missing_id-invalid.log
```

CTest first builds a passing object target and then expects the failing object
target to be rejected. Each pair uses the same source, includes, language
standard and build configuration. The compile definition selects the test case,
and there is no link step. Full output is saved as
`build/<preset>/compiler_errors_*-{control,invalid}.log`. The harness also looks
for a fixture type or function name absent from the build command, or a stable
fragment of our own assertion text. Updating an assertion that supplies one
of these fragments also requires updating the expected fragment in CMake. The
checks do not compare diagnostic paths, layout or full compiler wording.
Runtime checks remain active in Release. Use separate build trees for
different compilers. For example, to reproduce the Clang Debug logs:

```sh
CXX=clang++ cmake --preset debug -B build/clang-debug
cmake --build build/clang-debug
ctest --test-dir build/clang-debug --output-on-failure
cat build/clang-debug/compiler_errors_*_missing_id-invalid.log
```

The concepts, `requires` and `consteval` examples require C++20.
`static_assert` and SFINAE-based detection have earlier precedents
(`static_assert` dates to C++11), and `if constexpr` dates to C++17.
The assertion variant here uses C++20 requirement expressions.

## Conclusions

- The same missing member was rejected in all three designs. Both compilers reported the
  rejected expression, a library-authored contract, or a failed overload
  followed by a constraint note, depending on the API.
- The constrained example fell back for a non-integral argument. A
  `static_assert` in the selected template body rejected the same call.
- Both compilers rejected the invalid channel during constant evaluation.
  The primary diagnostics described the evaluation failure. The range rule
  came from the library source.

## Primary sources

- C++20 working draft N4861, [requires expressions](https://timsong-cpp.github.io/cppwp/n4861/expr.prim.req)
  and [overload viability](https://timsong-cpp.github.io/cppwp/n4861/over.match.viable).
- N4861, [static assertions](https://timsong-cpp.github.io/cppwp/n4861/dcl.dcl#2),
  [immediate functions](https://timsong-cpp.github.io/cppwp/n4861/dcl.constexpr)
  and [constant expressions](https://timsong-cpp.github.io/cppwp/n4861/expr.const).
