# Finite batches of asynchronous operations

**Status** · Deferred

## Summary

A program may discover the number of independent requests only after
reading its input. Revisit a same-thread batch join when a consumer
demonstrates a cost from sequential awaits or fixed groups and needs
results in input order.

## Context

In 0.2.0, [`when_all`](../docs/language/async.md) takes a fixed list of
cold operations and produces an ordered tuple. Its result shape follows
the call. A runtime-sized batch would need storage for a variable number
of children and results, all with a common success type and failure set.

## Deferred work

### Join a runtime-sized batch

Compare a collection of transferred operations with a dedicated batch owner.
Both must retain the input backing until every child closes. Establish stable
slots before starting children and keep the batch size fixed during execution.
Decide whether results can be constructed in their final positions or need
an owner that keeps their existing backing alive.

Use fixed `when_all` as the baseline for observable behavior. Start children
in input order. A child failure requests cancellation of its siblings.
Preserve the selected failure while they close. A cancellation request alone
cannot release their borrows. An invocation stop closes the group and stops
the invocation. Keep that outcome separate from cancellation and recoverable
failures.

Specify the result for empty input, the point at which a caller can cancel,
and cleanup if construction or startup fails partway through. Account for
each slot separately, including completed results awaiting delivery and a
provider that finishes after cancellation.

## Validation

Use empty, singleton and larger batches. Force reverse completion order,
a tie, a late provider response, parent cancellation and a child failure
during startup. Count starts and releases per child. Verify ordered delivery,
no access after release and exactly one cleanup of each initialized slot.

Compare sequential awaits, fixed groups and the candidate on the same
workload. Measure latency, peak live storage, stack depth and dispatch cost.
Check that generated code size stays independent of completion order.
