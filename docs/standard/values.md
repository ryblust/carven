# Numbers, reflection, and checks

[Standard library](README.md) · [std::core](api/core.md) · [std::meta](api/meta.md) · [std::testing](api/testing.md) · [中文](../zh/standard/values.md)

## Parse and bound a number

Choose the type you want to read, then call its `parse` function. This example reads `126` as a `u16` and uses `clamp` to keep the result between 0 and 100. It prints `100`.

```carven run
let count = u16::parse("126")?;
println(count.clamp(0, 100));
```

Signed and unsigned integers have widths 8, 16, 32 and 64 (`i32`, `u32`, etc.). Use `usize` for lengths and `isize` for signed machine-sized values. `f32` and `f64` select floating precision. `bool` holds a truth value, `char` a Unicode scalar, and `void` denotes the absence of a result. The core types also include [text](text.md), [vectors](collections.md), and `Range` for ranges such as `0..count`.

- `T::parse(text)` consumes the entire input. Integers use base ten. Only signed types accept a leading minus. Whitespace, a leading plus, invalid syntax or an out-of-range value fail with `NumberParseError::Invalid`. Import `NumberParseError` from `std::core` when naming it.
- Floating parsers accept exponents, infinity and NaN. Check `x.is_finite()` for finite-only input. `abs()` and `sqrt()` preserve the floating type.
- `min(other)`, `max(other)` and `clamp(low, high)` preserve the numeric type. Bounds must satisfy `low <= high`. Floating minima and maxima propagate NaN. Equal inputs keep the receiver, including the sign of zero.

## Inspect a value

```carven run
import std::meta using { active_case, field, meta }

enum State { Ready, Busy }
struct Job { id: i32, state: State }

let job = Job { id: 42, state: .Ready };
println(active_case(job.state).name);
const for member in meta<Job>().fields {
    println(member.name, field(job, member));
}
```

`active_case(value)` returns the current case name, zero-based index and payload count. `meta<T>()` describes the type, including its `kind`, `fields`, and `cases`. A static loop gives each field its own concrete type.

| Operation | Result |
| --- | --- |
| `is_integer<T>()` | Includes signed and unsigned machine-sized integers |
| `supports<T>(.Equality)`, `.Copy`, `.Default` | Query same-type equality, copying, or default construction |
| `field(value, member)` or `field(value, index)` | Project a field at a static position. Write access depends on the original storage |
| `meta<T>(i)` in a type position | Project a member type. `meta<E>(i, j)` selects payload type `j` of case `i` |
| `construct<T>(values)` | Build a struct from a tuple in field order |
| `construct<E>(i, values)` | Build case `i` with a payload tuple. Use `()` for no payload and `(value,)` for one |

`addressof(x)` borrows a location for reading. `addressof(&x)` requests write access. Import `swap` from `std::core` to exchange two writable locations of the same type with `swap(&a, &b)`. Swapping a location with itself leaves it unchanged.

## Report a test result

`assert(condition)` checks a program invariant. A failed assertion stops execution. Inside a test, `check(condition)` reports a failure and continues, `require(condition)` stops the current test on failure, and `fail()` reports unconditional failure. Each accepts an optional final message. Use `run_cases` in a test driver to report discovered names. A true result means discovery was handled.
