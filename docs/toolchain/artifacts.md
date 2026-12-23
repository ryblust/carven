# Generate and build C++

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/toolchain/artifacts.md)

Use `carven compile -o out/generated app.cv` to write C++ and a manifest.
Without `-o`, the destination is `build/generated`. Give each product its
own output directory. For a quick look use `carven compile --stdout app.cv`.

## Choose the entry

| Product | Command | Who supplies the process entry |
| --- | --- | --- |
| Native application | `carven compile app.cv` | Carven for an explicit entry or executable top-level statements |
| C++ host | `carven compile --no-entry math.cv` | The host |
| Test executable | `carven compile --tests math.cv` | Generated test runner |

A declarations-only module can be translated on its own. Linking an
executable requires one process entry. Use a separate binary for tests.
The result of translation still needs C++ compilation and linking.

## Read the manifest

Read `manifest.json` at the output root. Use `roots` and `inputs` to track
source dependencies. `artifacts` identifies generated resources relative to
that root. Keep the search order of `include_dirs`. Public C++ consumers use
headers under `carven/api/`. Internal module paths belong to the generator.

The [build integration](../../tests/integration/README.md) describes the manifest
consumed by CMake and xmake. `native_units` records the dependency graph.
The adapters use `native_sources` for the files to compile and
`system_libraries` for target-specific libraries. Compile each selected
source once. Add any third-party implementations owned by the application.
Reconfigure when an external input changes and the translation is marked
uncacheable.

## Native settings

Use matching pointer widths for host and target when computing values of
`isize` or `usize`. The runtime expects IEEE 754 binary32 and binary64 for
`f32` and `f64`. Preserve floating-point comparisons and evaluation order.
Enable exceptions in translation units that need to catch C++ exceptions.

The [SIMD types](../../crafts/carven/runtime/simd/types.hpp) select AArch64
NEON, AVX2 when enabled on x86, or a portable implementation. Use consistent
target flags across units sharing these types and inline definitions.
Define `CARVEN_SIMD_FORCE_PORTABLE` to test the portable path.

## External builds

Use the SDK with its CMake package or xmake rule installed under `share`.
Set `CARVEN_PREFIX` to the absolute toolchain prefix in your environment.
The following projects each build an `app.cv` containing `println(42);`.
Use a C++20 toolchain and the same target ABI for all linked units.

### CMake

Save this as `CMakeLists.txt`.

```cmake
cmake_minimum_required(VERSION 3.21)
project(demo LANGUAGES CXX)
find_package(Carven CONFIG REQUIRED)
add_executable(app)
carven_target_sources(app app.cv)
```

```sh
cmake -S . -B out -DCarven_DIR="$CARVEN_PREFIX/share/cmake/Carven"
cmake --build out
```

Use `carven_target_sources(bridge NO_ENTRY bridge.cv)` for an existing
library target and `carven_target_sources(suite TESTS checks/suite.cv)` for
a dedicated test executable. See the [three-target example](../../tests/integration/cmake/CMakeLists.txt).

### xmake

Save this as `xmake.lua`, then run `xmake build app` and `xmake run app`.

```lua
includes(path.join(os.getenv("CARVEN_PREFIX"), "share", "xmake", "carven"))
set_languages("c++20")
target("app")
    set_kind("binary")
    add_rules("carven")
    add_files("app.cv")
```

Use `add_rules("carven", {entry = false})` for a C++ main, or
`add_rules("carven", {tests = true})` for a separate test binary.
See the [mixed project](../../tests/integration/xmake/xmake.lua).

Carven discovers imported modules and reports generated inputs. The external
builder selects targets, native flags, rebuilds and linking. Add authored C++
implementations and third-party libraries to the target that uses them.
