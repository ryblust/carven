# Keyword index

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/language/keywords.md)

## Keyword index

Carven reserves 33 keywords. You cannot use them as variable, parameter, field, function or type names. You can use them in [module paths](modules.md). The sections after the table explain which other names have a special meaning only in certain contexts and which follow ordinary name lookup.

| Keyword                                    | Role                                                                                                               |
| ------------------------------------------ | ------------------------------------------------------------------------------------------------------------------ |
| `as`                                       | [Explicit type conversion](types.md) or [import alias](modules.md) |
| [`async`](async.md)               | Declare a cold async function, an async test, or a lexical child with `async let`                                  |
| [`await`](async.md)               | Await completion within the owning execution context                                                               |
| [`break`](control.md)       | Leave the nearest loop                                                                                             |
| [`catch`](failures.md)            | Handle matching typed failures                                                                                     |
| [`class`](aggregates.md)          | Declare a value class with private fields and operations                                                           |
| [`const`](constants.md)           | Declare constants, compile-time functions, and static control                                                      |
| [`continue`](control.md) | Start the next loop iteration                                                                                      |
| [`else`](control.md)           | Fallback branch of an if                                                                                           |
| [`enum`](aggregates.md)           | Declare a numeric or payload enum                                                                                  |
| [`export`](modules.md)            | Expose a declaration to other Crafts                                                                               |
| [`false`](lexical.md)             | Boolean false literal                                                                                              |
| [`fn`](functions.md)              | Declare a function or callable-view type                                                                           |
| [`for`](control.md)           | Iterate a sequence or loop with steps                                                                              |
| [`if`](control.md)             | Conditional branches, value branches, and pattern guards                                                           |
| [`import`](modules.md)            | Import a module, C++ header, or native function                                                                    |
| [`in`](control.md)            | Introduce a for iteration source                                                                                   |
| [`is`](control.md)                | Match a compatible type in a pattern                                                                               |
| [`let`](bindings.md)              | Declare an immutable runtime variable                                                                              |
| [`match`](control.md)             | Select a branch using exhaustive patterns                                                                          |
| [`nullptr`](pointers.md)          | Null pointer literal                                                                                               |
| [`private`](modules.md)           | Restrict module declarations or class operations                                                                   |
| [`rethrow`](failures.md)          | Rethrow the failure currently being handled                                                                        |
| [`return`](control.md)     | Return from the current function or lambda                                                                         |
| [`struct`](aggregates.md)         | Declare a value structure with named fields                                                                        |
| [`test`](entry-testing.md)        | Declare a runtime or compile-time test                                                                             |
| [`throw`](failures.md)            | Raise a failure or declare a function failure contract                                                             |
| [`true`](lexical.md)              | Boolean true literal                                                                                               |
| [`try`](failures.md)              | Establish failure recovery or produce a recovered result                                                           |
| [`using`](modules.md)             | Select imported names                                                                                              |
| [`var`](bindings.md)              | Declare a mutable runtime variable                                                                                 |
| [`while`](control.md)       | Execute a conditional or conditionless loop                                                                        |

## Contextual keyword self

`self` is an identifier token. As the first parameter name of a class operation, it selects a receiver and must have no type annotation: `self` is Read, `&self` is Write, and `&&self` is Take. `fn read(self: Counter)` is rejected, as is `self` in a later class-operation parameter position. Outside that parameter list, ordinary bindings such as `let self = 2;` and free-function parameters such as `fn echo(self: i32) -> i32 => self;` are valid. See [value classes](aggregates.md).

```carven run
class Counter {
    value: i32,
    fn create(value: i32) -> Counter => { value: value };
    fn read(self) -> i32 => self.value;
}

let counter = Counter::create(3);
println(counter.read()); // 3
```

## Other special spellings

| Spelling                                         | Where it is special                                                                                 | Outside that position                                     |
| ------------------------------------------------ | --------------------------------------------------------------------------------------------------- | --------------------------------------------------------- |
| `cpp`                                            | `import(cpp)`, `export(cpp)`, and the exact `#[cpp]` fragment marker                                | Ordinary identifier, such as `let cpp = 3;`               |
| `r`, `f`, `c`                                    | Adjacent raw, interpolated, and C string prefixes                                                   | Ordinary identifiers; whitespace breaks prefix adjacency  |
| `_`                                              | Discard bindings and wildcard patterns                                                              | No referenceable discard variable; `_name` is ordinary    |
| `i32`, `String`, `Vector`, `Range`   | Default standard-module bindings; aliases retain identity                                           | Declarations, imports and type parameters can shadow them |
| `ptr`                                            | Structural pointer syntax; reserved for module declarations, type parameters and import local names | Ordinary runtime locals may still use the name            |
| `println`, `assert`, and other builtin callables | Ordinary lookup finds the builtin when no nearer declaration shadows it                             | May be shadowed by ordinary declarations                  |

At a type position, `ptr` requires `<...>` immediately in its type form: an ordinary value binding called `ptr` does not make `ptr` a standalone type.

These mechanisms differ: contextual syntax does not imply global reservation, and an identifier token does not guarantee that every declaration position admits its spelling. There is no escaped-identifier syntax for using `if` as a variable name. `new`, `delete`, and `static` remain ordinary identifiers.

## Keyword combinations

A keyword may participate in several forms. This table links each combination to its rules.

| Spelling                                  | Rules                                                                                                                                              |
| ----------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------- |
| `const name = ...`                        | [Constant declarations](bindings.md)                                                                                                |
| `const fn`                                | [Compile-time functions](constants.md)                                                                                           |
| `const async fn`                          | [Compile-time async functions](async.md)                                                                  |
| `async let` / `cancel(child);`             | [Lexical children and cancellation](async.md)                                                           |
| `await operation?`                        | [Completion and failure propagation](async.md)                                                                  |
| `fn name<T, throw E>`                     | [Parameterized functions](functions.md) and [failure-set parameters](failures.md) |
| `const name: T` (function parameter)      | [Static parameters](functions.md)                                                                                       |
| `const if` / `const match` / `const for`  | [Static control](functions.md)                                                                                             |
| `const { ... }` / `const "label" { ... }` | [Constant blocks](constants.md)                                                                                           |
| `const test`                              | [Compile-time tests](entry-testing.md)                                                                                         |
| `async test` / `const async test`         | [Async tests](entry-testing.md)                                                                                               |
| `import(cpp)` / `export(cpp)`             | [Native function boundaries](../interop/README.md)                                                                                                  |

## Builtin names and syntax symbols

`Operation` and `when_all` are built-in types and operations with ordinary identifier names imported from `std::async`; `async` and `await` are reserved syntax. `self` has a contextual receiver role, and `ptr<T>` is structural type syntax with its own reservation rules. Importing or aliasing a declaration does not alter any of these syntax rules.

See [standard modules and defaults](modules.md) for which names need imports, and the [builtin API reference](../standard/README.md) for their signatures and behavior.

`&`, `&&`, `?`, `=>`, `..`, and `..=` are syntax symbols, not keywords. Their rules are in [access and ownership](ownership.md), [failure contracts](failures.md), [functions](functions.md), and [operators](operators.md). See [types and conversions](types.md) for type spellings and available types.


Import SIMD types explicitly from `std::simd`.
