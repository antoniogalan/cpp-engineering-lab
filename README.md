# cpp-engineering-lab

Reproducible modern C++ engineering experiments accompanying LinkedIn articles.

## Experiments

- [Units belong in types, not variable names](experiments/01-units-in-types/README.md)
- [Copying the payload does not make iteration safe](experiments/02-copying-payload/README.md)
- [Compiler errors are part of your API](experiments/03-compiler-errors-as-api/README.md)

## Build and test

Requirements: a C++20 compiler, CMake 3.20 or newer, and Ninja. No third-party
C++ libraries are required.

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
./build/debug/experiments/01-units-in-types/units_example

cmake --preset release
cmake --build --preset release
ctest --preset release
```

Set `CXX=g++` or `CXX=clang++` before the first configure. Use separate build
directories when switching compilers. GitHub Actions runs both compilers in
Debug and Release on Ubuntu 24.04. Package versions follow that runner's apt
repositories; the toolchain is not hermetically pinned.

CTest runs the experiments' runtime and expected compilation failure tests. For
each negative fixture it first builds a positive control from the same source,
then builds the invalid variant with the same compiler and configuration.
Diagnostics are saved as `build/<preset>/*-{control,invalid}.log`.
The fixture targets are excluded from the normal build and tested serially to
avoid concurrent build-tool invocations in the same directory.

## Experiment 01 validation history

GCC 15.2.0: direct compilation and execution with `-std=c++20 -O0 -g` and
`-std=c++20 -O3 -DNDEBUG`. Each configuration covers the example, runtime tests,
four positive controls and four rejected invalid uses.

CMake/CTest 4.2.3 and Ninja 1.13.2 have also been validated with GCC 15.2.0:
configuration, build and all five CTest tests passed in both Debug and Release.
Each negative test compiled its positive control and rejected the intended
invalid conversion. The initial GitHub Actions run also passed all four matrix
jobs (GCC and Clang, Debug and Release), as confirmed by the repository owner.
The subsequent checkout action update still needs a CI run.
No benchmarks are included.
