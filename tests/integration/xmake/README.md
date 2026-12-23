# Xmake integration

Set `CARVEN_PREFIX` to the installed Carven directory.
Select your C++20 or newer compiler and language mode in Xmake.

```lua
includes(path.join(os.getenv("CARVEN_PREFIX"), "share", "xmake", "carven"))
set_languages("c++20")

target("app")
    set_kind("binary")
    add_rules("carven")
    add_files("main.cv")
```

Run `xmake` and `xmake run app`. List Carven source roots in `add_files`.
Carven follows imports. Xmake owns native sources, compiler flags, incremental
compilation and linking.

## Native dependencies

Declare external native implementations directly in Xmake, including those
used by an imported Craft. For example, if `main.cv` imports `math::api` and
the Craft needs `bridge.cpp`, add a library to the project and depend on it
from `app`.

```lua
target("arithmetic")
    set_kind("static")
    add_files("crafts/math/bridge.cpp")

target("app")
    set_kind("binary")
    add_rules("carven")
    add_files("main.cv")
    add_deps("arithmetic")
```

Each build invokes `carven compile` once per selected Carven target. The
rule reads `native_sources`, `include_dirs` and `system_libraries` from
[the manifest](../README.md#reading-a-translation) and adds
them to the existing Xmake target.
It never queries the project or Craft `build.cv`. Declare native header
search paths and any extra dependencies in Xmake. If adding an optional
header can change `__has_include`, make that choice an explicit build input
or request a rebuild.

## Entry points and tests

A binary gets a Carven entry by default. A C++ host supplies its own main
with `entry = false`. Static and shared libraries default to no entry.
Inputs compiled without an entry must have no executable Carven root.

```lua
target("host")
    set_kind("binary")
    add_rules("carven", {entry = false})
    add_files("library.cv", "host.cpp")

target("suite")
    set_kind("binary")
    add_rules("carven", {tests = true})
    add_files("library.cv", "checks/*.cv")
    add_tests("inline")
```

The host includes the generated `<carven/api/library.hpp>` and calls
`export(cpp)` functions. Run `xmake test` for the suite. Explicitly list
each root that owns inline tests. The public `compile --tests` command
produces a complete runner with its own main. Use a separate binary for
a native test harness. The old `tests = {entry = false}` setting is rejected.

From the Carven repository root, run
`python3 tests/integration/xmake/verify.py "$CARVEN_PREFIX"`. The script copies
the example to a temporary project and verifies both entry styles, the
inline suite, the external library, SDK inputs and incremental edits.

Some Xmake builds compare file times at whole-second resolution. Two
rapid edits within one second can leave a native object unchanged, including
in a plain C++ project. Use `xmake build -r` if necessary. The replay starts
each new edit in the next timestamp interval. The rule itself never changes
timestamps or invalidates native build records.
