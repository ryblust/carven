# Command line

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/toolchain/cli.md)

Use `carven --version` to identify the toolchain and `carven help COMMAND`
to list options. In the forms below, square brackets indicate optional
arguments. Pass arguments to a program after `--`.

## Projects and programs

```text
carven init <directory>
carven build [options] [target]
carven run [options] [target | file.cv] [-- args...]
carven test [options] [name | file.cv]
carven query [options] [script.cv]
carven clean [options]
```

| Command | Selection and result |
| --- | --- |
| `init` | Create a directory with `build.cv` and `src/main.cv`. Use `.` for the current directory |
| `build` | Build the enabled targets by default, a named target, or a group with `-g NAME` |
| `run` | Build and launch a project executable or a standalone file. A standalone build defaults to Debug |
| `test` | Run inline or declared tests by name or `-g NAME`. A file argument selects interpreted tests |
| `query` | Print the effective plan as JSON. The default script is `build.cv`. Add `--sources` for owned files and imports or `--dependencies` for observed filesystem inputs, including on failure |
| `clean` | Remove registered build products and standalone caches. Select a profile to limit cleanup. The default covers both profiles |

Use `--debug` or `--release` to select a profile. For project builds, runs
and tests, `-j N` or `--jobs N` limits concurrent jobs. Supply a positive
integer. `--group` is the long form of `-g`. Jobs apply only to project targets.

`carven test file.cv` accepts `--trace` and `--max-steps N`. It runs the
file's [static tests](../language/entry-testing.md) first, then its runtime
tests in the interpreter. Imported dependencies still initialize their
program constants. Importing another Craft does not select its tests.

## Source files

```text
carven check [--json] file.cv
carven lint [--json] file.cv
carven fix [--dry-run] file.cv
carven interpret [--trace] [--max-steps N] file.cv [-- args...]
carven compile [-o DIR] [--no-entry | --tests] roots...
carven dump [tokens | ast] file.cv
```

- `check` analyzes the file and its imports, including required static
  evaluation. A library can pass without a program entry. Use `test` to
  run tests, including `const test`.
- `lint` reports suggestions. `fix --dry-run` prints the verified replacement.
  `fix` writes it to the file. See [diagnostics](diagnostics.md).
- `interpret` executes top-level statements or an explicit entry. Use
  `--trace` to follow runtime statements, calls and returns on stderr.
  The program can write to the same stream. External C++ calls require
  bindings supplied by the interpreter host.
- `compile` translates all roots into one [output directory](artifacts.md).
  `--output` is the long form of `-o`. For a preview without writing
  files, omit `-o` and use `--stdout` for the requested modules or
  `--stdout=all` for all generated C++. `--reachability` requires an
  explicit output directory, bypasses product reuse and writes
  `carven/reachability.json`.
- `dump` prints token kinds, byte ranges and spellings, then the syntax tree.
  Choose one view to restrict output.

The interpreter has no default runtime step limit. `--max-steps N` sets
a nonnegative limit shared by nested calls. Zero permits no steps. Each
runtime test starts with a fresh budget. The option leaves compile-time
limits unchanged and places no time limit on input or waiting.

Add `--timings` to these source commands or to build, run, test, query and
clean. Wall-clock stages go to stderr. Nested stages can overlap. Compare
the total directly instead of summing the rows.

For [source formatting](diagnostics.md), use `carven format`. For
[project navigation](inspect.md), use `search`, `inspect` and `rename`.

## Offline reference

Run `carven doc` with a module, declaration or diagnostic code in any directory.
It reads the standard library from the same installation without opening a
project or executing a build script.

```sh
carven doc std::meta
carven doc Vector
carven doc Vector.push
carven doc Vector::with_capacity
carven doc std::fs::read_text
carven doc CV-BORROW-CONFLICT
```

Use `Vector.push` to look up a method you call on a value. Its `&self` parameter means the vector must be writable. The value you push can be read or transferred. Use `Vector::with_capacity` to look up a function you call on the type itself.

The command displays the declaration’s documentation when available. If several declarations match, choose one of the qualified names shown. If you only know part of a name, use [search](inspect.md).
