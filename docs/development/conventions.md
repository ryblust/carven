# Engineering conventions

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/development/conventions.md)

Use these conventions when writing Carven, C++ or documentation for this
repository. See the [design principles](principles.md) to compare approaches
and the [testing guide](testing.md) to verify your change.

## Organize sources by responsibility

A directory can group related components or hold the files that implement
one component. Prefer subdirectories in the first case and files in the
second. Keep an entry point with the contracts, state and operations it
coordinates. A build plan, a test driver or a fixture can sit beside the
directories it selects. For example, `benchmarks/build.cv` defines the
products and `benchmarks/run.cv` runs the suites. Give each workload its
own directory.

Split a large file when a reader can understand and change an operation
independently. Identify who owns mutable state, which interface the new
file needs and which way dependencies run. Keep a single owner for each
invariant. If both halves need most of each other's private state, revisit
the boundary. File length alone is a poor reason to split.

Choose a short, descriptive word for a file when practical, including
`.cv`, `.cpp` and `.hpp`. Use `lower_snake_case` for directories, files,
functions, fields, variables and constants. Use `UpperCamelCase` for types
and enum cases. Preserve established acronyms such as `UTF8` and `SIMD`.
Distinguish IDs, indexes, counts and units. Keep names clear after selective
import. `JSONValue` and `TOMLValue` can appear together, while `Duration`
needs no module prefix.

## Modules and interfaces

- Keep shared compiler code under `src/`, companion tools under `tools/`
  and maintenance scripts under `scripts/`. Put standard APIs and their
  providers under `crafts/carven/std/`. Shared runtime support belongs
  under `crafts/carven/runtime/`, grouped by domain.
- Group imports by relative module, project module, external Craft,
  standard library and native headers. Sort independent imports by path.
  Select the names used. Keep a namespace qualifier where it identifies a
  native API. Use `as` to disambiguate a local name.
- Use `private` for declarations local to a module. Omit the qualifier for
  sharing inside a project or Craft. Use `export` for other Crafts. Choose
  the C++ direction separately. A `private export(cpp)` entry can expose a
  callable interface to C++ while keeping the Carven name local.
- Use a struct for plain data, a class for invariants and lifetimes, and a
  payload enum when cases carry different data. At a named construction
  site, use `...` when omitted fields should take their defaults.
  Keep algorithms in Carven where existing operations express the behavior.

## Code that explains its effects

Keep control flow in reading order. Use a pipeline when each step consumes
the previous result. Name values you use more than once. Choose ordinary
loops for accumulation, and static iteration when an index or type must
be known in each iteration.

Make mutation and transfer explicit at the relevant call. Last use alone
does not give permission to take a value. Return the value directly when the return
statement already transfers ownership. Choose borrowing only when its lifetime
and invalidation rules are clear to the caller.

Use typed failures for recoverable conditions and assertions for internal
invariants. Throw where a failure is detected. Let the caller decide
whether to recover or propagate it. If the causes share the same fields, use a
record. If they need different data, use an enum with payloads.

When a signature lists four or more failures, check how callers handle each
one. Group related causes where enough context is available to preserve
recovery options. Keep failures distinct when they need different handlers.

## Native C++

### Headers and interfaces

Keep generated code, runtime headers and ordinary SDK consumers compatible
with C++20. Hosting uses C++23. Check library feature support before using a
newer facility in a shared header. Verify each public header in a standalone
consumer without a precompiled header.

Put declarations in self-contained `.hpp` files and ordinary definitions in
`.cpp` files. Keep template and constant definitions visible where needed.
If time traces show repeated expensive instantiation for the same types,
consider an ordinary function that instantiates the template in one file.

Include the matching interface first, then project, third-party, standard
and platform headers. Sort independent includes by path within each group.
Preserve ordering required by macros. Use full paths such as
`<carven/runtime/collection/array.hpp>` for SDK headers. Keep private helpers
in the class that uses them or in an unnamed namespace in the implementation.

Keep platform behavior in the provider for the operation. Use
`carven::standard` for standard adapters and `carven::runtime` for shared
support. Include the public contract from the implementation. Keep a single
declaration of each native interface.

### Values and control flow

- Use trailing return types for named functions. Make single-argument
  constructors `explicit` unless conversion is part of the interface.
  Pass policy choices such as budgets and permissions explicitly.
- Use `constexpr` for required constant initialization, `const auto` for
  read-only values and `auto` for values you modify or move from. Use
  `const auto&` for a read-only borrow. Prefer `static_cast` for conversions
  it supports. Initialize named record fields in declaration order. Spell out
  meaningful empty states, flags and optional values.
- Own resources with RAII. Pass small values by value, text by
  `std::string_view` and read-only ranges by `std::span<const T>`.
  Use references for required objects and pointers for optional ones.
  Document when growth, moves or destruction invalidate a view. Keep the
  owner alive and its storage stable until asynchronous work completes.
- Return early on invalid inputs. Preserve evaluation order when simplifying
  expressions. Use `std::get_if` to probe a variant and `std::get` when the
  active alternative is established. Pass a checked value to helpers.
- Translate recoverable exceptions inside the C++ adapter before returning
  to Carven. Use `noexcept` when the implementation guarantees that no
  exception escapes. Reserve termination for broken internal invariants.

## Source and reference text

Use a comment when a caller needs a fact the signature leaves out, such
as a unit, a bound, an invalidation rule or a cost. Omit it if the signature
is enough. Place `//` immediately above the declaration at the same
indentation. Separate implementation notes with a blank line.

For built-ins, keep the explanation with the compiler's operation metadata.
Run `carven interpret scripts/docs/reference.cv` to refresh the API reference. Update
the corresponding Chinese translation in `docs/zh/standard/symbols.json`.

Run `carven format check .` and review focused rewrites with
`carven format FILE`. Keep C++ consistent with the repository's
[format configuration](../../.clang-format).

Keep a rule in the reference for its topic. Link to it from tutorials,
and keep repository-specific procedures in the development guide.
Start a tutorial with a task and a result the reader can verify. Tag code
blocks with `carven run` for a complete standalone example and `carven`
for a fragment. Name files for
multi-file examples. Keep code, units and results aligned across languages.
Check links and examples with the same SDK as the documented behavior.
