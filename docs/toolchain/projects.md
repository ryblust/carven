# Projects and tests

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/toolchain/projects.md)

A project’s `build.cv` tells Carven what to build and which files to start from. Run `carven init demo` and enter the `demo` directory. The generated plan defines one executable and lists only its entry file.

```carven
import std::build using project;

project({
    targets: [
        {
            name: "demo",
            sources: ["src/main.cv"],
            ...
        }
    ],
    ...
})?;
```

Replace `src/main.cv` with the following program.

```carven run
private fn twice(n: i32) -> i32 => n * 2;

fn main() {
    println(twice(21));
}

test "twice doubles a positive number" {
    check(twice(21) == 42);
}
```

```sh
carven query --sources
carven build --release demo
carven run demo
carven test demo
```

The query lists the sources. The build selects Release for that invocation.
The run uses the plan's default profile and prints `42`. The test command
selects the product's inline tests. To run the file's tests through the
interpreter, use `carven test src/main.cv`.

## Add files by role

| File | How to include it |
| --- | --- |
| `src/math.cv` | Import a declaration with `import math using twice;` after moving the function there and removing its module-private qualifier |
| `tools/report/main.cv` | Add a target with that physical root. Its module name is `tools.report.main` |
| `crafts/meter/api.cv` | Import an exported declaration through `meter::api` |
| C++ implementation | List it in the consuming target's sources and supply native options as needed |
| Independent test driver | Add a named entry to `BuildPlan.tests` |

Imports bring in dependencies. Only the first `src/` directly under the
project root is omitted from module names. Distinct files at `math.cv` and
`src/math.cv` would compete for the same name. Use `source_files` to select
a tree of independent roots. Keep test fixtures outside that selection.

## Scale the plan

- A target can be an `Executable`, `StaticLibrary` or `SourceLibrary`.
  Declare product dependencies by name. Use `groups` for commands such as
  `carven build -g tools`. A disabled target remains available by explicit
  request or dependency.
- Use `profiles.debug` and `profiles.release` for settings that differ by
  profile. The plan defaults to Debug. Set `options.settings` for common
  settings and `options.native` for include directories, libraries, defines
  and extra compile inputs. Keep `cxx` empty to select the paired xclang.
  An explicit driver path selects a custom toolchain.
- Put local invariants in inline tests. They can use private declarations
  in their module. Use independent consumers to verify public interfaces.
  A named test target can pass arguments and built product paths to a driver.
  Use `carven test -g NAME` for a test group.

A `SourceLibrary` can supply a platform-specific implementation of an SDK
header. List the exact header in `headers` and add the library as a dependency
of the product that uses it. The SDK supplies defaults for other headers.
For example, the browser Playground provides its own output stream. Selecting
a different C++ compiler with `cxx` alone leaves the SDK defaults in place.

## Script execution

Use `carven build --release` to select a Release build. With
`carven interpret build.cv -- build --release`, the words after `--`
are [script arguments](../language/entry-testing.md). They change the
build only if the script reads them and applies them to the plan.

A project command tells `project` which action to perform. A custom script
can also use [`ResolvedProject`](../standard/api/build.project.md) to
resolve a plan once and request several actions from a build host.

See the [example plan](../../examples/build.cv) for a mixed C++ target and
the [compiler plan](../../build.cv) for groups and independent tests.
