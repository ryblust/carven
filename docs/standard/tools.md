# Build and analysis scripts

[Standard library](README.md) · [std::build](api/build.md) · [std::compiler](api/compiler.md) · [std::analysis](api/analysis.md) · [Toolchain](../toolchain/README.md) · [中文](../zh/standard/tools.md)

## Describe a project

Save this script as `build.cv` and place a program in `src/main.cv`. From the project directory, run `carven query build.cv` to inspect the plan or `carven run hello` to build and execute the program.

```carven
import std::build using project;

project({
    targets: [
        { name: "hello", sources: ["src/main.cv"], ... }
    ],
    ...
})?;
```

`BuildPlan` is ordinary data. Assemble it with functions and loops when targets depend on configuration. `project(plan)` submits it to the build host. A project command supplies the action. When interpreting a script directly, the plan supplies the default profile (`Debug` unless changed). The script handles its own arguments. An independent native application needs a build host to execute actions.

- `BuildTarget` describes an executable, static library, or source library. Use the entry file as the root for Carven imports. List additional independent sources, native inputs and dependencies explicitly. Use `source_files` for file lists and directory trees. Its language filter applies to trees.
- `BuildPlan.tests` holds independent `TestTarget` declarations. Product tests follow imports from the selected target. An explicit case list overrides runner discovery. `disabled` excludes an automatic root while retaining explicit selection.
- `BuildProfiles` selects debug and release settings. `BuildOptions` carries native settings and inputs. Keep common settings on the plan and target-specific choices on the target. Use `LinkLibrary::Hosting` to link the paired Hosting archive.

| Module | Purpose |
| --- | --- |
| [std::build.project](api/build.project.md) | Resolve a plan once, query outputs, or run selected builds, tests and programs |
| [std::build.command](api/build.command.md) · [std::build.arguments](api/build.arguments.md) | Identify project commands and parse explicit argument lists |
| [std::build.actions](api/build.actions.md) · [std::build.clean](api/build.clean.md) | Run a source file or project command, clean standalone products |

## Consume generated C++

`compile(sources, destination)?` from `std::compiler` returns a `Compilation`. Use the returned artifacts, include directories and native units to select the files for this compilation. A directory can also contain files from earlier runs. `CompilerError` preserves the message and diagnostics.

- [std::compiler.installation](api/compiler.installation.md) locates the toolchain and C++ driver. [std::compiler.paths](api/compiler.paths.md) supplies include directories and [std::compiler.path](api/compiler.path.md) checks module identifiers.
- [std::compiler.providers](api/compiler.providers.md) lists sources, headers and system libraries for native implementations.
- [std::compiler.link](api/compiler.link.md) describes system libraries. [std::compiler.timing](api/compiler.timing.md) marks the start and end of a phase.

## Analyze a project

Open a session with `Project::open(directory)?`. Give each query a work budget and use `await` to get its result.

For the installed SDK, call `await project.standard(work)?`. The result contains public declarations and diagnostic codes. Each declaration includes its signature and any available documentation. Look at `kind` to tell a receiver method (`method`) from an associated function (`associated`). Each diagnostic gives the code, title and category used by the compiler.

To analyze the project’s own sources, use the same session.

1. `scan` returns a snapshot. `scan_profile` selects a profile. `scan_documents` replaces the complete set of unsaved changes for files already known to the project.
2. Check `Coverage`. A limited or partial result cannot establish absence. Pass the current revision to `inspect` for positions in input order. After a new scan, use its revision.
3. `preview_edits` checks proposed edits in memory. Use `validate_entries` or `trace_entries` to check selected entries. Compare snapshots with `source_impact` and semantic reviews with `semantic_impact`.
4. Await `close()` on normal completion. After cancelling an in-flight request, await `abort()` to discard the stream and reap the child.
