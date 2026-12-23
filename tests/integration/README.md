# Using Carven as a source generator

Start with the [CMake target](cmake/CMakeLists.txt) or the
[Xmake project](xmake/xmake.lua). Both projects have their own native library,
a Carven application, a C++ caller and a separate test executable.
The [Hosting client](hosting/build.cv) is a separate example of using the
standard build system to link a C++ host. The [Playground](../../website/wasm/README.md)
uses the same translation manifest with a WASI toolchain and browser host.

## Who owns the build?

| Decision | Owner |
| --- | --- |
| Which source roots belong together, which target supplies main, whether to build tests | Project author |
| Import resolution, type checking, generated C++ and headers, links between generated units, translation inputs | Carven compiler |
| Runtime headers and implementations, platform requirements of those implementations | Matching SDK |
| Native targets for third-party libraries, compiler options, include order, dependency tracking, object reuse and linking | External build system and its C++ compiler |

A Craft import gives the translator a source module. The project declares
any native library that implements its foreign functions. Both examples work
with deliberately invalid project and Craft `build.cv` files in the replay.
A client that actually wants to read a Carven project can request
`carven query` separately.

## Reading a translation

Run the compiler in the source root, with one output directory per independent
translation. Use `--no-entry` when C++ supplies main, or `--tests` for a separate
test program. A single translation can take several roots.

```sh
out="$PWD/build/translation"
"$prefix/bin/carven" compile -o "$out" main.cv
```

Read `$out/manifest.json` directly. Each invocation publishes the complete
unit graph and a list of sources for the requested roots. The compiler follows
the implementation dependencies and selects SDK sources from the headers
used by those units. The [SDK declarations](../../crafts/carven/std/compiler/providers.cv)
also supply the standard build system.

| Field | Use |
| --- | --- |
| `native_sources` | Absolute paths to compile once for this translation, including selected SDK implementations and any explicitly submitted native sources |
| `include_dirs` | Preserve the reported search order |
| `system_libraries` | Select the library groups for the target platform and `all` |
| `inputs[].path` | Track the resolved Carven sources alongside the compiler and requested roots |
| `artifacts[].path` | Track generated files relative to the manifest directory, including the manifest itself |
| `cacheable` | Reports eligibility for translation reuse. A false value requires reevaluation when external inputs can change |
| `test_runner` | Present and true for a generated test entry |

Keep the full `native_units` graph for tools that select a different set of
roots. The flat list describes one translation. The client declares additional
C++ implementations, supplies header dependencies and chooses how to rebuild.
Use a separate output directory for each target. Regenerate after moving the SDK.

## Replaying the consumers

Run the [replays](replay/) from the repository root with a matching Carven
interpreter. Set `CARVEN_PREFIX` to the absolute path of the SDK under test.
CI uses the checkout compiler as the driver and a relocated SDK as the
consumer would. Each replay prints its own temporary path and explicitly checks cleanup
on success. Call `keep()` on the directory when debugging a replay.

```sh
export CARVEN_PREFIX="/path/to/installed toolchain"
carven interpret tests/integration/replay/manifest.cv
carven interpret tests/integration/replay/hosting.cv
carven interpret tests/integration/replay/cmake.cv
carven interpret tests/integration/replay/xmake.cv
```

The CMake and Xmake replays require their respective tools and a native C++
compiler. CMake uses Ninja. Run each replay independently. The external
projects contain only the files a consumer needs.

To compare a package with the installation that produced it, keep the
`.sha256` file next to the archive. Run this check with the system tar
and either `shasum` on macOS or `sha256sum` on Linux and Windows (Git Bash).

```sh
carven interpret tests/integration/replay/archive.cv -- carven.tar.gz "/path/to/installed toolchain"
```

The check reads the archive independently of the installer. It verifies
the checksum and compares the license, installation marker and every Craft
source, including hidden files. The other replays exercise the unpacked
binaries, native headers and build integrations.
