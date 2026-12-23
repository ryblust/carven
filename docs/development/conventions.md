# Engineering conventions

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/development/conventions.md)

Use these conventions when writing Carven, C++ or documentation for this
repository. See the [design principles](principles.md) to compare approaches
and the [testing guide](testing.md) to verify your change.

## Modules and interfaces

- Keep reusable compiler code under `src/`, tool entry points under `tools/`,
  standard APIs under `crafts/carven/std/` and native support under
  `crafts/carven/runtime/`. Keep public headers small and self-contained.
  Keep platform details inside the implementation of each operation.
- Choose one short, descriptive word for a file when practical. Use the
  same rule for `.cv`, `.cpp` and `.hpp`. Use `lower_snake_case` for files,
  functions, fields, variables and constants. Use `UpperCamelCase` for types
  and enum cases. Keep established acronyms such as `UTF8` and `SIMD`.
  Distinguish IDs, indexes, counts and units.
- Group imports by relative module, project module, external Craft and
  standard library. Sort each group by module path. Import the names used.
- Use `private` for declarations local to the module, including helpers used
  by its tests. Leave the qualifier off for sharing inside a project or Craft.
  Use `export` for other Crafts. Use `import(cpp)` for a C++ implementation
  or `export(cpp)` for a C++ entry.
  A program entry used only by its module can be `private fn main`.
- Use a struct for plain data, a class to maintain invariants or manage
  lifetimes, and an enum with payloads when each case carries different data. Put
  algorithms in Carven where existing operations express the behavior.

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

- Keep generated code, the runtime and ordinary SDK consumers compatible
  with C++20. Hosting uses C++23. Check for library support before using
  newer facilities in a shared header.
- Put declarations in self-contained `.hpp` files. Keep templates and
  constant definitions visible to their users. Put ordinary implementations
  in `.cpp` files. Use a trailing return type for named functions.
- Include the matching interface first, then project, third-party, standard
  and platform headers. Sort independent includes within each group.
  Preserve dependencies imposed by macros and native import order.
- Own resources with RAII. Pass small values by value, text by
  `std::string_view` and borrowed ranges by `std::span`. Use a reference for
  a required object and a pointer for an optional one. State when a view
  expires. Keep its owner alive across asynchronous work.
- Keep platform code in its provider. Use `carven::standard` for standard
  adapters and `carven::runtime` for shared runtime support. Use explicit
  native targets for external APIs. Translate recoverable C++ exceptions
  inside the adapter before control returns to Carven. Mark nonthrowing
  boundaries `noexcept` when the implementation satisfies that contract.

## Source and reference text

Use a comment when a caller needs a fact the signature leaves out, such
as a unit, a bound, an invalidation rule or a cost. Omit it if the signature
is enough. Place `//` immediately above the declaration at the same
indentation. Separate implementation notes with a blank line.

For built-ins, keep the explanation with the compiler's operation metadata.
Run `carven interpret reference.cv` to refresh the API reference. Update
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
