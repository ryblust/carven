# Lazy sequence views

**Status** · Draft

## Summary

Find the first two matching records, transform them and stop reading.
A loop already expresses that task. A reusable view would let a caller save
the selection rule, iterate over it twice or choose a different way to
consume the results. The remaining questions concern storage, callback
lifetimes and the cost of repeated traversal.

## Context

In 0.2.0, the [pipeline](../docs/language/operators.md)
`input |> step(arg)` calls `step(input, arg)`. The ordinary call
determines access, evaluation, failures and when work starts. For example,
`(&score) |> increase(3)` passes a writable variable. Replacing the argument
with `score` would lose the required Write marker.

A pipeline can already use `map` from `std::parallel`. That call returns a
vector. The lazy operations below are proposed library functions. Their
behavior belongs to their declarations and does not change pipeline syntax
or name lookup.

## Design

### Restartable traversal

Start with borrowed slices and integer ranges. Retain the slice descriptor
and its borrowing relationship or save the range bounds. Each pass starts
with a fresh position and count. Use Read access for elements.

| Proposed call | Work requested by the consumer |
| --- | --- |
| `filter(source, predicate)` | Test each candidate once, skipping rejected elements |
| `map(source, transform)` | Produce one result per requested element and retain it while downstream operations use it |
| `take(source, count)` | Stop after delivering at most `count` elements |
| `collect(source)` | Build an independent vector of the delivered values |
| `fold(source, initial, combine)` | Start from a copy of the initial value and combine in traversal order |

Construction evaluates the arguments and stores callbacks. The first three
calls request no elements during construction. A loop or either of the last
two calls drives traversal. An empty fold returns its initial copy.

For example, consider the following proposed composition.

```text
values |> map(double) |> filter(positive) |> take(2) |> collect()
```

With input `[-1, 3, 0, 4, 5]`, the result is `[6, 8]`. Both callbacks run
four times. The final `5` is never requested. Changing the limit to zero
skips both callbacks while preserving construction effects. Repeating a
traversal repeats the requested work. A callback that writes through a
capture can therefore observe changes from an earlier pass.

### Storage and cleanup

Keep owned callback state with the view. Copying the view copies that
state and preserves any references to outside storage. A returned view
may borrow caller storage. Reject a return that would retain a slice of
a local vector or refer to a temporary callback holder.

Keep a mapped value alive through its last use in the current iteration.
Check any borrows retained by a result, a new accumulator or a callback
write before releasing that value. Release rejected values immediately.
On `break`, return or failure in the loop body, release active temporaries
without making another request.

Start with callbacks whose failures are handled internally. Apply ordinary
static execution rules at each invocation. A stored callback can be valid
to construct even when a static consumer cannot invoke it. Check retention
of a completed constant separately.

## Open decisions

- Which operations can ordinary functions, closures and explicit cursors
  supply? Compare a cursor with direct `for` iteration before extending the
  list of iterable types. Keep operations discoverable through imports.
- Can a returned view preserve every source and capture lifetime across
  module boundaries? Before storing views in a vector, account for element
  selection, replacement, removal and release of the last borrow.
- Does a single-pass producer need the same operations? A producer would
  transfer ownership and close on early exit. Requiring that contract for
  a restartable slice would change its uses and cost.

## Validation

Compare the proposed calls with a direct loop. Count callback invocations,
copies, allocations and releases for empty input, nested limits, rejection,
early exit and repeated traversal. Check reversed ranges and a closed range
ending at the largest integer.

Run the same admitted examples during static execution, interpretation and
native execution. Compare loop and pipeline results, effects and lifetimes.
Inspect generated C++ for intermediate collections and measure compilation,
code size and execution for both a local view and a returned view.
