# Dynamic values and contracts

**Status** · Exploration

## Summary

A service or collection may need to store values of different concrete types
and invoke the same operations on each. Select a consumer that needs both a
checked interface and a way to hold the hidden value. Decide how conformance,
storage and lifetime should appear in source before choosing a dispatch table.

## Design

Compare the consumer with existing alternatives. A callable view borrows a
target with one signature. A registry can use static reflection to generate
dispatch over a known enum. Hosting can bind typed C++ services and object
references. Identify which required operation, extension or ownership rule
these alternatives cannot express.

For example, a service that draws and closes a resource could borrow it for
drawing and consume it on close. A caller retaining a drawing result might
still need the resource. The interface must describe that dependency before
erasing the implementation type.

### Start with a finite registry

Use the [scene loader](../examples/registry/scene.cv) and a decoder for
versioned messages. Bind stable external names to permitted cases. Select
each payload type statically and construct only the matched case. Compare
unknown names, removed versions, invalid payloads and nested tuple arguments.
An unrecognized tag must leave state unchanged. Measure compile time and
code size as the registry grows. Consider an open interface only if an
independently delivered implementation cannot join this finite set.

## Open decisions

1. **Conformance.** Compare explicit nominal conformance with checking
   available members at conversion. Specify receiver access, parameter and
   result types, retained backing and declared failures. Diagnose a missing
   or incompatible member at the attempted conversion.
2. **Holding form.** Choose a borrowed or owning form for the first consumer.
   Specify construction, passing, returning, copying, Take and destruction.
   Expose which party must keep the value alive. Evaluate shared, nullable
   or inline storage only if the consumer needs it. `class(form)` and
   `dyn Contract` remain possible spellings.
3. **Dispatch.** Evaluate each operand once and preserve access and cleanup
   through success and failure. Compare generated adapters with a table of
   fixed signatures. Account for conversion, allocation and indirect calls.
   A native interface needs an explicit carrier, lifetime and ABI. Generic
   operations need a bounded set of concrete calls before code generation.

## Deferred work

### DEFER-01 — Existential containers and polymorphic elimination

Reopen when a caller must supply an algorithm that operates on a container's
hidden element type and fixed operations cannot express it. In a candidate
package `exists T. (Evidence<T>, Payload<T>)`, elements can share one hidden
type. Two independent packages can use the same dispatch machinery with
different types. Comparing across packages needs explicit type equality,
a common package or a heterogeneous comparison rule.

A callback must work for every admitted hidden type. A result mentioning that
type must be packaged again or tied to an explicit type relation. Specify
aliasing, mutation and callback lifetime. A closed program could generate
adapters for a finite set of type and algorithm pairs. Loading further pairs
from plugins would require its own distribution and ABI agreement.

## Validation

Exercise two implementations through the same caller and reject a third with
incorrect access or failures. Check borrowed results after owner movement,
duplicate consumption, failure cleanup and destruction counts. Compare
interpreted and generated C++ behavior where supported. For existential
packages, add same-package and independent-package calls, rejected hidden
type escapes, repackaged results and a complete list of reachable adapters.

## References

- Mitchell and Plotkin, [Abstract Types Have Existential Type](https://www.cs.cmu.edu/~crary/819-f09/MitchellPlotkin88.pdf).
