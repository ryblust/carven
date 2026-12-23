# Entry points and testing

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/language/entry-testing.md)

To run a program with `carven run` or `carven interpret`, give it one entry point. A module without an entry point can still be checked with `carven check file.cv` or translated to C++ with `carven compile`. Checking also evaluates compile-time declarations.

## Choose an entry

Top-level executable statements form an implicit entry in source order. A top-level `let` or `var` is local to this entry. A top-level `const` declaration or `const` block belongs to the module and supplies no runtime entry. Functions cannot capture the entry's locals.

Alternatively declare `main`, optionally `async`. An entry used only in this module can be `private`. Visibility controls lookup by other Carven modules. It has no effect on entry selection. Choose either top-level execution or explicit `main` in a module. When linking generated C++, select one program entry.

```carven run
private fn main(args) {
    for argument in args {
        println(argument);
    }
}
```

Save as `main.cv` and run `carven interpret main.cv -- alpha beta`. The two lines are `alpha` and `beta`. The optional parameter must be a single name or `_`, without a type or access marker. It borrows a `Vector<String>` containing the arguments after `--`, preserving empty arguments and excluding the program name. The owner remains alive until async children finish.

To inspect the interpreter's own arguments, use `import std::process using arguments;` and handle the possible `ProcessError` from `arguments()`. In this example the result also includes `interpret`, `main.cv` and `--`.

An implicit entry can infer outward failures. Explicit `main` must declare any escaping failure, including when private. On normal completion the process discards the return value of `main` and exits with status zero, even for `return 7;`. An escaped typed failure produces a nonzero status and reports the type and payload on standard error. The interpreter can also show the throw site and call path. Native reporting uses the source entry location.

## Define and run tests

```carven
private fn twice(n: i32) -> i32 => n * 2;

test "double a value" {
    check(twice(21) == 42);
}

const test "integer division" {
    require(1 / 2 == 0);
}
```

A test can use private declarations in its module. Unnamed tests are
identified by source location. Tests take no arguments and must handle
all failures locally.

In a project use `carven test`, optionally followed by a product name,
a test target name or `-g GROUP`.

When you run `carven test file.cv`, the compiler first evaluates the file's
`const test` and `const async test` bodies. The interpreter then runs the
ordinary tests. An `async test` can await operations and start child tasks.
The runner closes those tasks before starting the next test.

`carven check` and `carven interpret` evaluate required constants and
`const` blocks in program code, but skip tests. To generate a native suite,
use `carven compile --tests file.cv`. Static tests run during test
compilation and have no entry in the generated runner.

## Conditions and failures

| Call | When the check fails |
| --- | --- |
| `check(condition)` | Report a failure and continue this test |
| `require(condition)` | Stop the current test and allow the runner to proceed |
| `fail()` | Stop the current test unconditionally |
| `assert(condition)` | Abort execution or fail static evaluation |

The first three need an active test, including when called from helpers. Direct calls evaluate a Boolean condition once and evaluate an optional text message only on failure. `fail(message)` always evaluates the message. A skipped message must still be well typed.

Use the first reported Carven source location to find the failing operation. A failed comparison may include the observed operands. A trap such as an invalid index or integer division by zero stops execution. A catch handles declared failures and cannot recover from traps or test stops.
