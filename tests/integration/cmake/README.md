# Using Carven from CMake

Use CMake 3.21 or newer and a C++20 compiler. Point CMake at the installed
Carven prefix. The package uses the compiler and SDK from that installation.

```cmake
cmake_minimum_required(VERSION 3.21)
project(example LANGUAGES CXX)
find_package(Carven CONFIG REQUIRED)

add_executable(app)
carven_target_sources(app app.cv)

add_library(bridge STATIC)
carven_target_sources(bridge NO_ENTRY bridge.cv)
add_executable(client main.cpp)
target_link_libraries(client PRIVATE bridge)
```

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/carven
cmake --build build
```

Call `carven_target_sources` once per target with all its `.cv` roots.
Paths are relative to the calling `CMakeLists.txt`. Module resolution starts
at `PROJECT_SOURCE_DIR`. Choose one entry mode per target.

| Mode | Entry |
| --- | --- |
| Default | Carven generates an entry if the source has one |
| `NO_ENTRY` | A native client provides `main` and can include `<carven/api/bridge.hpp>` to call an `export(cpp)` function from `bridge.cv` |
| `TESTS` | Carven generates a standalone test runner. Register the executable with CTest |

## Build ownership

Configuration runs `carven compile` once per target. CMake reads
`native_sources`, `include_dirs` and `system_libraries` directly from
[the manifest](../README.md#reading-a-translation). The generated headers and C++20 requirement propagate through
target dependencies. The compiler owns the files under
`<binary-dir>/carven/<target>/generated/`.

CMake owns the native build. Declare native files, flags and dependencies
of external Crafts in your project. The adapter never queries a `build.cv`.
See [the sample project](CMakeLists.txt) for a Craft
whose C++ implementation is a separate CMake library.

Carven inputs and generated files are CMake configuration dependencies.
The native build tracks included headers. Declare optional files and other
external inputs in your project if their appearance should trigger a rebuild.
Reconfigure explicitly after changes to untracked static inputs, environment,
or module search paths.

## Verify an installation

The [sample](CMakeLists.txt) exercises all three entry modes. Its
[Carven replay](../replay/cmake.cv) uses Ninja in a temporary copy with an invalid Craft build
script. It also checks source and header edits, module additions and removals,
failure recovery and repair of generated files.

```sh
cmake -S tests/integration/cmake -B build/client -DCMAKE_PREFIX_PATH=/path/to/carven
cmake --build build/client
ctest --test-dir build/client --output-on-failure

CARVEN_PREFIX=/path/to/carven carven interpret tests/integration/replay/cmake.cv
```
