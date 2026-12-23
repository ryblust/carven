# Variable declarations and scope

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/language/bindings.md)

## Declaration forms

Use `let` when a variable keeps its initial value and `var` when you need to change it. Use `const` when the compiler must compute the value. Give each declaration an initial value and end it with a semicolon. You can omit the type annotation.

```text
let name[: Type] = expression;
var name[: Type] = expression;
const name[: Type] = expression;
```

```carven run
let price = 12;
var quantity: i32 = 2;
const limit = 10;
quantity += 1;
println(price * quantity, limit); // 36 10
```

| Declaration | Initialization | Reassignable | Typical use                                     |
| ----------- | -------------- | ------------ | ----------------------------------------------- |
| `let`       | Runtime        | No           | Intermediate results and unchanged local values |
| `var`       | Runtime        | Yes          | Accumulators, loop state, and mutable data      |
| `const`     | Compilation    | No           | Fixed data, array extents, and static arguments |

The table describes ordinary runtime code. Inside a `const` block or `const test`, `let` and `var` initialize local values during static execution; `var` still permits mutation.

Prefer `let`. Use `var` when you need to change the binding, its fields, or its array elements. Use `const` when a compile-time value is required. A runtime `let` initialized by a literal cannot substitute for a `const` required by a static parameter.

## let and var

`let` and `var` create local bindings that own their values. `var` permits assignment, compound assignment, and mutation through Write parameters; `let` does not grant those permissions. Pointer-target access still follows the target permissions in the pointer type.

```carven run
fn increment(&value: i32) {
    value += 1;
}

var total = 0;
increment(&total);
total = total + 2;
println(total); // 3
```

The argument's `&` must match the declared Write parameter. See [access and ownership](ownership.md) for copying, transfer, and borrowing.

The following examples are rejected independently:

```carven
let count = 1;
count = 2; // Compile error: a let binding cannot be reassigned.
```

```carven
var count: i32; // Compile error: an initializer is required.
```

## const

A `const` initializer must execute at compilation. Named source functions it calls must be declared `const fn`; known lambdas must satisfy the static execution requirements. Type checking, executor admission, and execution budgets apply to the initializer.

```carven run
const fn twice(value: i32) -> i32 => value * 2;

const capacity = twice(3);
let values: [i32; capacity] = [1, 2, 3, 4, 5, 6];
println(values.length()); // 6
```

A module constant requires a name. See [constants](constants.md) and [functions](functions.md) for `const fn`, constant blocks, static parameters, `const if`, `const match`, and `const for`.

## Type annotations and inference

A type annotation supplies an expected type to the initializer. Without it, the initializer determines the type: unsuffixed integers usually use `i32`, and unsuffixed floating literals usually use `f64`. Assignment and later use cannot change an established binding's type.

```carven run
let small: u8 = 12;
let wide = 12i64;
var count = 1;
count = 2;
println(small, wide, count); // 12 12 2
```

An established `i64` value cannot be assigned directly to an `i32` variable. Use an admitted [`as` conversion](types.md) when conversion is intended. An initializer cannot be omitted to request a default value; write `var count = i32 {};` or the corresponding `Type {}`.

## Scope and shadowing

A local name becomes visible only after its type and initializer have been checked. A same-named reference in the initializer selects an existing outer binding. Function bodies, branches, and loops establish their corresponding local scopes.

```carven run
let value = 4;
if true {
    let value = value + 1;
    println(value); // 5
}
println(value); // 4
```

Top-level `let` and `var` bindings are locals of the implicit program entry; module functions cannot capture them. A top-level `const` is a module constant that functions can reference. See [modules](modules.md) for module lookup and visibility.

## Discard binding `_`

`_` discards the name, creates no referenceable variable or unused-binding warning, and can repeat. `_name` is an ordinary name. A runtime discard still evaluates its initializer and keeps the produced value until the enclosing scope ends. A local `const _` still requires a constant initializer; a module constant cannot be named `_`.

```carven run
let _ = 1 + 2;
let _ = 3 + 4;
let _answer = 42;
println(_answer); // 42
```

## Recursive tuple targets

Local `let`, `var`, and `const` accept nested tuple targets with exact arity and nesting. The initializer executes once; each named runtime element is an independent complete owner with the declaration's mutability. Discarded elements live until the scope ends. Module constants retain a single named target.

```carven run
fn coordinates() -> (i32, (i32, bool)) => (12, (34, true));
var (x, (y, active)) = coordinates();
x += y;
println(x, active); // 46 true
```

Read decomposition copies an existing owner; `let (a, b) = &&pair;` transfers the complete source. Taking one decomposed binding leaves siblings available. Local const decomposition freezes once and selects constant elements. See [tuples](aggregates.md).
