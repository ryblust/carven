# Cross-thread handoff beyond parallel map

**Status** · Exploration

## Summary

A worker can already process independent inputs with `std::parallel`. Decide
what additional guarantees a program would need to transfer work between
threads, share mutable state or keep a worker alive across calls. Start with
a use that exceeds the existing map operations.

## Context

Carven 0.2.0 provides two [parallel map operations](../crafts/carven/std/parallel.cv).
Both take a positive slot budget that includes the caller. The caller observes
results and failures in input order even when workers finish out of order.

| Operation | What crosses the boundary |
| --- | --- |
| `map` | The worker reads an element. The call keeps the backing alive until workers finish, including on failure |
| `map_prepared` | The caller prepares inputs in order and transfers them to workers. Preparation may run ahead of failure |

The [compiler](../src/semantic/program/handoff.cv) checks the selected
worker, its callees and the values it uses. Workers can read a shared slice
when its elements qualify. A transferred result or failure must remain valid
independently. A pointer nested inside a shared record can invalidate the
handoff. A worker that prints through a helper also fails the check.

The [formatter](../tools/format/main.cv) uses `map_prepared` to separate
file loading from worker processing. Use that workload as a baseline.

Async children and `ByteChannel` run on one driver thread.
Their cancellation and lifetime rules provide no general synchronization
between threads.

## Open decisions

### Which values can move or be shared?

Compare a worker borrowing a batch until it joins with a worker receiving
owned messages across several batches. For each, trace every reference in
the input, captures, successful result and failure. Specify who may mutate
or destroy the backing, when those rights change and which thread releases
native resources.

Use the existing worker checks as the baseline. Identify any property
that only a native provider can establish, such as whether a callback can
reenter a library or release a handle on another thread.

### How are conflicting accesses prevented?

Two Write parameters can refer to the same variable in one Carven call.
Running such writes concurrently would require an additional rule. Compare
disjoint partitions with a synchronized shared owner. Show how each
prevents conflicting access through aliases, including aliases in records
and native code. Identify which cases require checks at run time.

### Which operations establish ordering?

For a scoped worker, specify which writes are visible at startup and after
join. For a queue, specify when a successful send makes data visible to a
receiver, who owns an unsent value and what happens to pending work on
closure. Define how startup failure, cancellation and shutdown affect these
guarantees. The caller must know when it can reuse or release storage.

## Deferred work

Revisit blocking waits when an application needs coordination across worker
lifetimes. Specify how a wait releases and reacquires access, handles wakeups
and interacts with a single-thread async driver. Revisit atomic operations
when a shared-state algorithm demonstrates a need for them. Include memory
ordering, fallback behavior and compatibility with C++ accesses.

## Validation

Use a single slot and several slots. Force out-of-order completion, competing
failures, partial startup and shutdown with work pending. Verify the visible
result, the last possible use of each borrowed input and the thread that
destroys each transferred value.

Test nested pointers, borrowed failure payloads, calls through helpers and
conflicting writes. Require diagnostics at the responsible handoff. Run
native stress tests and compare throughput, memory, startup and shutdown
costs against sequential code and the existing parallel operations.
