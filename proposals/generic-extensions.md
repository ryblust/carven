# Generic boundaries and value-dependent types

**Status** · Exploration

## Summary

A Carven library can use a generic algorithm internally and expose a concrete
wrapper for each C++ signature. Decide when the cost of maintaining those wrappers
justifies specifying a finite set of native entry points. Type formation from
static values is a separate question.

## Context

In 0.2.0, [named functions](../docs/language/functions.md) can take type
and failure-set parameters. A predicate used as a requirement runs under
the restrictions on signature checks. A false result rejects the application.
A result that depends on an unknown type waits for that information. The
compiler checks each selected operation against its operands.

A static function parameter can specialize a body while its signature and
layout stay fixed. [Reflection](../docs/language/reflection.md) selects
field, tuple element, array element and enum payload types by static position.
Use those operations as the baseline for generic decoding and traversal.

## Open decisions

### Which native instances belong to a library?

Consider a library exporting the same algorithm for two record types. Its
C++ client may be the only caller of one of them. In the opposite direction,
a generic Carven function may reach a native provider through several modules.
Generic `import(cpp)` and `export(cpp)` declarations are unavailable in 0.2.0.

Compare these ways to define the boundary.

| Choice | Evidence to collect |
| --- | --- |
| Named concrete wrappers | Count repeated signatures, conversions and edits when a result or failure changes |
| Explicit list of instances | Show how the library names each entry, diagnoses duplicates and retains entries used only from C++ |
| Instances reached by Carven calls | Show which imports are required and how an external caller can discover the available exports |

For each candidate, resolve Carven types, access, failures and retained
borrows before generating the interface. Keep C++ overload resolution local
to the native call. Distinct declarations with identical layouts can still
require different providers.

Choose an extension only if a real library needs it and the generated
interface remains predictable under changes to unrelated callers.

## Deferred work

### Values in type identity

Revisit when a caller needs a value to determine a type or layout, such as
a result whose array length depends on an input dimension. First compare
a caller-supplied result type and an ordinary static parameter.

Define which values participate in identity, how equal values normalize
and how inference handles a missing dimension. Distinguish recursion that
reuses an instance from a chain that continually increases a dimension.
An execution budget limits evaluation cost and cannot establish finiteness.

### Generic lambdas

Revisit when a local callback must work at several types and a named
generic helper with explicit state becomes burdensome. Specify when captures
are created, whether calls at different types share state, and how each
call determines its result, failures and borrowing relationships.

## Validation

- Compile a separate C++ client from the published headers, link it and
  exercise successful calls and typed failures in both directions.
- Change a nested type, remove a caller and add a same-shaped type from
  another module. Compare the interface and diagnostics after a fresh build
  and an incremental build.
- Test repeated instances, finite permutations, growth and missing arguments.
  Report the source application responsible for an unsupported instance.
  Measure build time, generated code size and wrapper maintenance together.
