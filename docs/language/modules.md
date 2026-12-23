# Modules and visibility

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/language/modules.md)

## Three import path forms

Put imports at the start of the file. For example, `import std::json using JSONValue;` lets you use `JSONValue` in this module. Other modules must import the name themselves. Importing a module leaves its entry point untouched. Its required compile-time code still runs during analysis.

In a [project](../toolchain/projects.md), `src/model/item.cv` defines
`model.item`. Use `import model.item using Item;` to select its `Item`.
Only the top-level `src/` is omitted. For example, `tools/gen/src/item.cv`
defines `tools.gen.src.item`.

A Craft is a group of modules under `crafts/<name>/`. Ordinary project
modules share a separate domain. The form of the import determines where
lookup starts. For an importer in `crafts/foo/models/user.cv`:

| Import path | Lookup starts at | Selected file |
| --- | --- | --- |
| `std.utf` | The current domain's root | `crafts/foo/std/utf.cv` |
| `.std.utf` | The importing module's directory | `crafts/foo/models/std/utf.cv` |
| `json::parser` | The named Craft | `crafts/json/parser.cv` |
| `std::utf` | The standard library in the `carven` Craft | `crafts/carven/std/utf.cv` |

The first two forms stay within the current domain. The last two use a
qualified path, with `std::utf` as shorthand for `carven::std.utf`.
An import must resolve to an existing module other than the one importing it.

Each source has one canonical module path. Components match
`[A-Za-z_][A-Za-z0-9_]*` and may be keywords. A leading `crafts` requires
both a Craft name and a module path. A later `crafts` component has no
special meaning. The compiler checks every explicit root and follows imports
recursively. Unused candidate files stay outside the analysis.

End a single selection or `using *` with `;`. A list such as
`using { Point, length }` ends at the closing brace. The same punctuation
applies to [C++ header imports](../interop/README.md), which supply native
declarations independently of Carven modules. The linter can report an
import that no reference uses.

## Standard modules and defaults

Some standard declarations are built into the compiler and need no source
file. They follow the same lookup and visibility rules as declarations in
the module's source. Conflicting declarations are errors.

| Module | Default names | Examples requiring an import |
| --- | --- | --- |
| `std::core` | Scalar types, `str`, `String`, `Vector`, `Range`, `addressof`, `assert` | `swap`, `NumberParseError` |
| `std::io` | `print`, `println`, `eprint`, `eprintln` | `stdin` |
| `std::testing` | `check`, `require`, `fail` within tests | |
| `std::meta` | | `meta`, `field`, `active_case`, `construct`, `supports` |
| `std::simd` | | Vector and mask type names |
| `std::async` | | `Operation`, `when_all`, `yield_once` |

Importing a function binds only the selected declaration. You can propagate a parse failure with `u16::parse(text)?`. Naming `NumberParseError` in a catch or signature also requires `import std::core using NumberParseError;`. A module can expose source and built-in declarations under the same lookup rules.

## Library source organization

A library's entry module exports its public declarations. For example,
`std/utf.cv` exports the UTF API and imports helpers from separate modules
such as `std/utf/scan.cv`. Directories group files without importing them.
To use a public submodule such as `std::simd.scan`, import it by its own
path.

## Import aliases

```carven
import std::core using String as Text;
import std::async using { Operation, when_all as join }
```

The name before `as` must be visible in the target module. The name after
`as` is the only local name introduced by that selection. Both must be
ordinary identifiers. The alias keeps the original declaration's identity,
type, access and failure rules. A default binding remains available, so
`print as write` leaves `print` in scope.

A single selection or a list item can have an alias. A wildcard cannot.
You may select the same declaration under different names. Repeating a
local name is an error, regardless of import order.

## Declarations and lookup

Modules may declare functions, structures, classes, enums, constants, tests, constant
blocks, and C++ source fragments. Function, structure, class, enum, and constant names
share one module namespace. Duplicate module declarations are invalid; function
overloading is not supported.

Bare source declaration names require identifier tokens, so reserved keywords
cannot name declarations. Only `ptr` has an additional reservation for module
declarations, type parameters, and import local names, because `ptr<T>` and
`ptr<&T>` are structural type syntax. Named builtin exports can be shadowed.
Runtime locals, parameters, and members retain their ordinary identifier rules.

Module path components and qualified/member components accept identifier-shaped
keyword tokens. This permits keyword-named native members and paths without
permitting bare source declarations with those names. Source-module `using`
selections still require ordinary identifiers. There is no escaped-identifier form.

Nominal and callable identities are collected across the closed compilation.
Declaration signatures, constants, and any function bodies needed
for static execution are completed through their dependencies. Declaration order
therefore does not control whether a module declaration can be named; valid
forward constant dependencies and forward or mutually recursive function calls
are supported. A cycle among constant-required facts is invalid.

Expression lookup selects lexical bindings, then module declarations and Carven
imports, explicit native selections, default standard bindings, and finally
opened C++ namespaces. Module declarations suppress wildcard candidates; explicit
Carven imports suppress wildcards but conflict with module declarations.
Several wildcard providers remain ambiguous even if they select the same entity.
Explicit native selections conflict with actual Carven bindings, but can replace
default names. A selected wrong-kind entity is an error; lookup never falls back
to a default because its contract would fit better.

Type positions select type parameters before this module layer and ignore runtime
locals and parameters. Expression qualifiers select lexical bindings and type
parameters before the module layer. A type parameter requires a concrete type
before it can supply associated operations. For runtime shadowing,
`fn f(String: i32) -> String` still names the default result type, but that
parameter blocks `String::from_str`. Import `String as Text` to use
`Text::from_str` in that scope. Literal suffixes, inferred types, and structural
syntax retain their canonical meanings independently of bound names.

A declaration in an inner lexical scope may shadow an outer binding; declaring
the same name twice in one lexical scope is invalid. Lambda bodies retain their
capture boundary: free runtime bindings must be captured explicitly.

## Visibility

Functions, structures, classes, enums and module constants follow the same
rules. The defining module determines visibility, regardless of the path
used to import it.

| Declaration form | Who can use it |
| --- | --- |
| `private` | The defining module |
| No modifier | Modules in the same Craft, or other ordinary project modules for a project declaration |
| `export` | All modules in the compilation, across Crafts |

Use the unmodified form to share declarations between ordinary source files.
Selecting an entry through the hosting API also works without `export`.
Within expressions, `::` selects type-associated operations, enum cases
or qualified native names. Refer to imported functions by their local
names, for example `join(...)` after the alias above.

A public signature cannot expose a user-defined type that its users cannot name. The type must be visible everywhere the signature is visible. This structural check recursively covers
function parameters, results, failure sets, nested callable types, structure
fields, enum payloads and underlying types, arrays, and a module constant's
type and normalized semantic value. Function bodies and the steps used to compute constants are implementation details. A type eliminated from the completed constant does not become part of its public interface. A violation uses a visibility error.
Class fields are private to the class body and may use module-private types;
class operations remain subject to their declared audience.

## Native functions

`import(cpp)` selects a native implementation. Prefix it with `private` to limit Carven calls to this module or `export` to allow calls from other Crafts. `export(cpp)` exposes a C++ entry and keeps ordinary Craft visibility. `private export(cpp)` restricts the Carven name to the module while retaining the C++ interface. A private representation appearing in a generated public C++ signature still affects native consumers. Use separate declarations for a cross-Craft Carven API and a C++ entry. Both can call the same implementation. See [C++ interop](../interop/README.md).
