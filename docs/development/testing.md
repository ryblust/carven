# Test a change

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/development/testing.md)

Start with a small example that shows what a caller should observe.
If the compiler must reject an input, isolate the smallest example that
triggers the error. Check the reason and location, then change only the
invalid part and verify that the corrected example works.

## Choose a test

| Question | Test location or command |
| --- | --- |
| Does a helper preserve a local invariant? | Inline `test` in its module |
| Does this operation work during static evaluation? | `const test` for the stage-specific behavior |
| Can an independent caller use the standard API? | [Standard consumers](../../tests/standard/), outside distributed Crafts |
| Did semantic analysis or C++ generation change? | `carven test -g compiler` |
| Did source discovery or invalidation change? | `carven test -g build` |
| Do the formatter and editor work on the same edit? | `carven test -g format` and `carven test -g editor` |
| Does the native caller observe the contract? | `carven test -g interop` and [external projects](../../tests/integration/) |

Run related input cases together in one process. Start a separate process
when the behavior depends on the command line, exit status, installation,
linker, terminal or process isolation. Assert the expected return values,
mutations and ownership changes directly. Match structured diagnostics by code and relevant
source range. Check exact text when presentation is itself the contract.

## Find the owning suite

The [root plan](../../build.cv) collects compiler behavior in `tests/analysis`,
`tests/execution` and `tests/host`. The last group exercises interpreter
bindings and pending operations. The separate `tests/hosting` suite embeds
Carven in C++. The programs in `tests/standard` exercise the public library API.

[External projects](../../tests/integration/README.md) exercise the installed
[CMake](../../cmake/) and [Xmake](../../xmake/) adapters. The [test driver](../../tests/run.cv)
runs the native suites, generated programs and installation checks. Use
`tests/fixtures` for inputs and `tests/support` for reusable test helpers.

## Reproduce and verify

Start in the repository root. These commands narrow a failure from the
compiler group to the `cpp-codegen` suite and then to its `pipeline` case.

```sh
carven test --release -g compiler
carven test --release cpp-codegen
build/release/bin/cpp-codegen.test build/release/bin/carven pipeline
```

For a language feature, compare static, interpreted and native behavior
where applicable. Audit uses in products, tools, Crafts, examples, tests and
embedded source strings. Keep an unusual spelling only where the case depends
on it. Check completion while typing, Hover, navigation, diagnostics after a
separate error, and recovery after undo.

After [bootstrapping](README.md), run `build/release/bin/carven interpret tests/run.cv` from the repository root. For native
changes, use `carven run --release scripts/review/tidy.cv -- --all --release --warnings-as-errors`
with clang-tidy installed. Check public headers from standalone consumers.

## Measure a performance change

Run `carven interpret run.cv -- --help` in [benchmarks](../../benchmarks/).
Keep the toolchain, CPU, input, build profile and job limit fixed. Check that both versions produce the same result or reject the input
for the same reason before you start timing. Alternate the two builds and
report cold, warm and edited runs separately. Track memory, code size and
compile cost as well as elapsed time. Confirm a local improvement on the
complete workload.

Measure the same binary twice to estimate noise. If the difference is
comparable to that variation, collect more rounds and report an
inconclusive result where appropriate. A single self-build or cold build
can locate a cost. Repeat it independently before claiming a regression.

For cross-language comparisons, specify whether the timer includes task
scheduling, allocation and input conversion. In the async `join2` workload,
Tokio spawns two tasks per iteration. Carven and C++ compose two operations
directly. The timings include these scheduling choices and cannot isolate
the cost of the languages.

## Keep a reproducible record

Record the revisions compared, machine, toolchain, flags, exact commands,
input and expected result. Include the measurements and what they cover.
Keep failure cases and logs with the experiment. Put the conclusion and a
small reproducible example in the relevant guide.
