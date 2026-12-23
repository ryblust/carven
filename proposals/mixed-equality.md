# Equality between different types

**Status** · Exploration

## Summary

A generic search may compare an element of type `T` with a key of type `U`.
Determine whether callers need to ask if that comparison is valid before
selecting a search implementation. The question concerns existing equality
rules. Domain-specific comparisons remain ordinary functions.

## Context

In 0.2.0, the [query](../docs/language/reflection.md)
`supports<T>(.Equality)` asks whether two values of type `T` can be compared
for equality. Two successful queries leave the relationship
between the types unknown.

| Operands | Same-type queries | Direct comparison |
| --- | --- | --- |
| `i32` and `bool` | Both true | Rejected |
| `String` and `str` | Both true | Compares UTF-8 bytes |
| `f64` and `f64` | Both true | Follows floating-point equality |

The [collection functions](../crafts/carven/std/collections.cv) check key
requirements separately. For example, `valid_key<f64>()` returns false.

## Open decisions

### Does a search need a query for both operands?

Start with a search over a slice of owned text using a borrowed key.
Try direct equality, an explicit comparator and a projected key.
Use a second example where the caller needs a fallback for an incompatible
pair. If callers already know which comparison they want, passing that
function expresses the policy directly.

Consider a two-type query only if a reusable algorithm needs to select
between those paths. Specify whether it describes the expression `left == right`
or the input accepted by a particular search call. A call can adapt an
argument before comparison. Test named values of established types so
literal inference cannot hide that distinction.

A query about an expression would have to use the same type rules as the
expression. The actual operation still checks access, lifetime and evaluation
order at its use site. A Boolean result grants no additional operations.

## Validation

Check both operand orders, equal and unequal numeric types, owned and
borrowed text, and nested tuples. Include a generic wrapper with one type
still unknown. Compare direct calls with the selected branch during static
execution, interpretation and native execution.

For each rejected comparison, show the two operand types and the responsible
expression. Verify that selecting a fallback skips the other branch's effects
and that each evaluated operand runs once. Retain the existing interface if
the examples need only explicit comparison functions.
