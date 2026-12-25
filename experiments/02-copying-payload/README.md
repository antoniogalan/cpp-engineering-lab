# Copying the payload does not make iteration safe

## Question and conclusion

Which structured bindings copy an element, and can a callback erase that
element while the range-for continues? A by-value binding constructs a local
pair, which keeps its own payload alive through the loop body. The range-for
still advances an iterator into the original container. Erasing the current
element invalidates that iterator in all three containers tested here.

The project builds as C++20. Structured bindings and all five loop forms shown
here work in C++17. The demo, unsafe sources, move-only fixture and traversal
helpers also use C++17 facilities. The runtime tests use C++20's
`map::contains` and `unordered_map::contains`.

## Construction counts

Each loop traverses a named lvalue container with three elements. The following
counts apply to `std::map<int, Payload>`, `std::unordered_map<int, Payload>`,
and `std::vector<std::pair<int, Payload>>`.

| Declaration | What the names refer to | Payload copies | Payload moves |
| --- | --- | ---: | ---: |
| `auto [id, payload]` | Local pair | 3 | 0 |
| `const auto [id, payload]` | Const local pair | 3 | 0 |
| `auto& [id, payload]` | Original pair | 0 | 0 |
| `const auto& [id, payload]` | Original pair through const access | 0 | 0 |
| `auto&& [id, payload]` | Original pair through a deduced lvalue reference | 0 | 0 |

Dereferencing these iterators yields an lvalue. A by-value declaration
initializes a hidden pair from that lvalue, then binds the two names to its
members. Adding `const` makes the local pair const and still requires the copy.
With `auto&&`, lvalue deduction makes the hidden declaration an lvalue
reference. For the two maps, the key is const even through a mutable pair.

`Payload` increments counters in its copy and move constructors. The
experiment resets them after setup and between loops, and passes the payload to
the observation helper by reference. Assignments are outside this measurement.
The counts describe constructions and support no timing conclusions.
The compile-only fixture uses the same move-only payload and map for both
variants. The reference control builds, and the by-value variant is rejected
because copying the pair would require a deleted payload copy constructor.

## Payload lifetime and iterator validity

For these named containers, the conceptual expansion of
`for (auto [id, payload] : data)` is:

```cpp
auto&& range = data;
auto current = range.begin();
auto last = range.end();
for (; current != last; ++current) {
    auto [id, payload] = *current;
    callback(id, payload);
}
```

The local pair and its payload live through the callback. That lifetime says
nothing about whether `++current` or the next comparison is allowed. A
reference binding can additionally dangle when its original element is erased.

| Container | Erasure | Insertion |
| --- | --- | --- |
| `std::map` | Invalidates iterators and references to erased elements only. | Preserves iterators and references. |
| `std::unordered_map` | Invalidates iterators and references to erased elements only. | Can invalidate all iterators if insertion causes rehashing. Rehashing preserves pointers and references to surviving elements. |
| `std::vector` | Invalidates iterators and references at or after the erase point, including the old past-the-end iterator. | Reallocation invalidates all iterators, pointers and references, including the old past-the-end iterator. Without reallocation, positions before insertion stay valid and those at or after it, including the old past-the-end iterator, are invalidated. |

The three sources in [unsafe/](unsafe/) each erase the current element through
a callback and let the loop continue. The loop then increments an invalidated
iterator, which is undefined behavior. These sources are excluded from the
default build, demo and CTest suite. Their output, failure or apparent success
cannot establish correctness. The optional target build below only compiles
and links them.

## Traversal contracts

The examples assume synchronous callbacks and single-threaded access. Callback
arguments are for use during the call. A callback that needs to keep a payload
must take its own copy.

| Strategy | Callback and visibility contract | Cost or trade-off |
| --- | --- | --- |
| A. Explicit iterator | The loop alone decides whether to erase the current element. It resumes with `it = data.erase(it)` or increments when it keeps the element. It reads `end()` again on each iteration. | The algorithm needs only an iterator. The example records visited keys for verification. The original container's erase costs still apply. |
| B. Deferred changes | Callbacks read the original entries and request erases or inserts through a queue. Requests become visible after traversal, in request order. An absent key can be erased harmlessly, and insertion into an existing key keeps its value. Direct mutation through another alias would violate the contract. | Stores one record per request. A throwing callback prevents the apply phase. Applying requests is not transactional if a container operation throws. |
| C. Owning snapshot | Callbacks may mutate the original immediately. The traversal still visits the entries and values copied before the first callback. | Copies the container and every payload up front, with storage for a second container. Independence depends on the payload's copy semantics. The experiment's payload owns its integer value. |
| D. Key snapshot | Captures the initial keys by value in traversal order. Before each callback it looks up the key again, skips a missing key and copies the current payload. A key absent at capture time is never visited. | Stores the initial keys and performs one lookup per key and one payload copy per visit. If a pending key is erased and reinserted, the replacement is visited. This example uses key identity. Distinguishing incarnations would require an identity such as a generation number captured alongside each key. |

A is tested on all three containers. It visits keys 1, 2 and 3 and erases odd
keys. B–D are tested on both map types. In the shared mutation scenario the
first callback erases or requests erasure of the current key and the other
initial key, then adds a new key. B and C visit both initial keys. D visits
only the first key and uses its local payload after erasing the original.
All three finish with just the new entry. The tests determine the current and
pending roles from the first callback and never assume an unordered-map order.
D also has a separate test for replacement under the same key.

## Build and test

Run from the repository root with CMake, Ninja and a C++20 compiler:

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
./build/debug/experiments/02-copying-payload/copying_payload_example

cmake --preset release
cmake --build --preset release
ctest --preset release
./build/release/experiments/02-copying-payload/copying_payload_example
```

Runtime checks remain active with `NDEBUG`. CTest builds the control and invalid
variants serially with the same configuration. It checks the build result and
the location of the compiler diagnostic, without matching the wording. The
logs are `copying_payload_move_only-{control,invalid}.log` in the build directory.
Use separate build trees when switching compilers.

To compile the isolated undefined-behavior examples without running them:

```sh
cmake --preset debug -B build/unsafe -DCOPYING_PAYLOAD_BUILD_UNSAFE=ON
cmake --build build/unsafe --target copying_payload_unsafe_map copying_payload_unsafe_unordered_map copying_payload_unsafe_vector
```

## Sources

- C++20 working draft N4861, [range-based for](https://timsong-cpp.github.io/cppwp/n4861/stmt.ranged) and [structured bindings](https://timsong-cpp.github.io/cppwp/n4861/dcl.struct.bind).
- N4861 container rules for [associative containers](https://timsong-cpp.github.io/cppwp/n4861/associative.reqmts), [unordered associative containers](https://timsong-cpp.github.io/cppwp/n4861/unord.req) and [vector modifiers](https://timsong-cpp.github.io/cppwp/n4861/vector.modifiers).
- Inspiration from wro.cpp, [A by-value structured binding copies the element but not the iterator](https://wrocpp.github.io/posts/structured-binding-copies-in-range-for/).

## Notes for a future post

- Show where the three copies come from, including with `const auto`.
- Follow the hidden iterator after the callback erases the original element.
- Choose a traversal by deciding when edits become visible and what a key identifies.
