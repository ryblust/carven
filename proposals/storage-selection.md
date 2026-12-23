# Automatic allocation elimination and storage selection

**Status** · Draft

## Summary

Extend automatic storage selection for ordinary containers where a program
establishes a bound on space or a stable set of keys. The remaining questions
are how to prove these facts across loops and calls, which allocation effects
must remain observable and where the savings justify extra analysis.

## Context

The backend already selects fixed local storage for eligible scalar Vector
literals and straight-line pushes. It can bound conditional pushes in acyclic
bodies, reserve capacity for selected loops and preallocate normal growth
capacity for selected returned vectors. Loop reservation still uses owned
storage. The standard library also offers an explicit `StaticIndex` over
unique keys. Ordinary HashMap and HashSet construction can include duplicates
and support later mutation.

## Design

### Evidence and plan lifetime

Track an owner separately from each generation of its backing. A map's index,
entries and nested String bytes can all have different lifetimes. Use resolved
operations and published type, access, lifetime and execution facts. A runtime
value can have a known shape without requiring static execution.

- Initialization starts a generation. Replacement ends it. A copy creates
  independent owning contents. Take transfers ownership and ends source use.
- Track contents, length, peak capacity, membership and entry order separately.
  A value write can preserve membership. Invalidate affected facts on alias
  writes, unmodeled calls, callbacks and exposed storage changes.
- At a join keep facts true on every continuing path. Both branches may insert
  the same keys with different values or in different orders. A union of
  possible keys needs separate presence information. Bound loop analysis and
  widen uncertain facts to a safe upper bound or unknown.
- Follow views, pointers, captures, returned values and pending operations.
  Ordinary pointers can expose an address without creating a tracked loan.

Select one plan for the covered region. Choices include direct consumption,
scalar locals, local arrays, a caller destination, immutable backing and
ordinary heap storage. Verify every use from construction through cleanup,
including copies, projections and early exits. At a shared interface either
establish a complete conversion and handoff or retain ordinary storage.

Local arrays need valid C++20 alignment, array lifetime and indexing. Read and
destroy only constructed elements. Keep local backing out of a heap owner's
deallocation path. Account for the peak bytes of overlapping allocations,
recursion and suspended frames. A small final length can hide large peak demand.

### STORE-02 — Bounded mutation

Start with a filter over a bounded input. Compare local backing with ordinary
growth and with reservation alone. Prove peak demand across loop iterations,
conditional pushes, append and local views. Preserve capacity queries, growth
effects, pointer equality, address stability and cleanup on partial failure.

For an immediate consumer, test whether it can receive elements directly.
Mapping preserves length and filtering supplies an upper bound. Neither
justifies a second traversal, repeated callbacks or an excessive reservation.
Keep intermediate storage where the order of effects, failures or retained
views requires it. Collecting from a Read still produces an independent owner.

### STORE-03 — Static map index

Identify a region with an exact, stable set of scalar or text keys. Permit
runtime values and proven value-only mutation. Evaluate three savings
independently. A known query can avoid a search, a shared index can avoid
building one, and further evidence may remove entry construction.

Compare direct comparisons, sorted arrays, dense integer indexes, set bitmaps
and perfect hashing. Check candidate equality on misses even for a perfect
hash. Bound index construction and provide a deterministic fallback.

Keep first-insertion order, contiguous entry views, duplicate insertion results,
the first stored value and destruction of unused arguments. Preserve valid
`find` and `find_mut` pointers. A shared index can point into independently
owned entries. Verify key equality and hashing against the resolved standard
implementation, including when loaded from an artifact.

### STORE-04 — Calls and final destinations

Compare bounded summaries for known helpers with internal specialization.
Record reads, mutations, retained backing, reentry and exits. Test returned
containers constructed in the caller's destination, including copy and Take
paths. Establish who owns each partial result when an operand or callee fails.

#### A bounded prefix inside an enum

Use the Formatter's [document nodes](../tools/format/document.cv).
`Kind.Concat` holds an ordinary `Vector<NodeID>`. Measure the cost of
moving that result into the final node before changing its representation.
For a closed layout, try holding the first few elements inside the space
already required by the largest case. On overflow, transfer the live
prefix once and continue in owned storage. Account for the tag, alignment,
observable capacity, outstanding views and moves of the enclosing node.
Keep the general representation at a boundary that requires it.

An isolated generated-C++ experiment on macOS arm64 covered 559 files.
Of 334,825 concatenations, 74.75% had at most four elements. A four-element
prefix reduced counted allocations from 2,763,740 to 2,003,809. Requested
bytes fell only 0.81%. The combined change measured 410.52 ms against
413.01 ms over eight interleaved runs, with no stable end-to-end gain.
Test final delivery, the prefix and both together. Include overflow by
one, large inputs and cleanup during a failed transfer. Observed sizes can
guide a threshold. They cannot establish a bound or guarantee stack use.

### STORE-05 — Broader lifetimes and contents

Select a consumer with nested owners, nontrivial native elements, captures or
suspension. Preserve observable construction, transfer and destruction during
growth. A suspended borrow needs backing that survives until its last use.
Compare frame growth with retaining the original heap allocation.

## Decision record

| ID | Direction |
| --- | --- |
| STORE-DEC-01 | Keep ordinary container APIs. Storage selection is optional. |
| STORE-DEC-02 | Separate semantic checks, optional evidence, plan selection and native realization. Unknown or exhausted analysis retains ordinary behavior without a diagnostic. |
| STORE-DEC-03 | Select a map index independently of entry storage. |
| STORE-DEC-04 | Local choices preserve shared ABI and storage observations. Public allocator and raw storage APIs remain independent. |

## Open decisions

- **OPEN-01 — Allocation and workload.** Select a bounded workload and target
  byte budget. Define which allocator calls and failures can move or disappear.
  Termination on allocation failure alone gives no permission to elide it.
- **OPEN-02 — Evidence.** For that workload, choose published relationships,
  plan lifetime, invalidation rules, use coverage checks and an analysis budget.
- **OPEN-03 — Operations and interfaces.** Identify the standard declarations
  and implementation evidence that admit STORE-03. For STORE-04, specify the
  callable boundary, representation conversion and cleanup protocol.

## Validation

Compare ordinary and specialized generation, interpreted results where
available and equivalent handwritten C++20. Inspect generated operations and
count allocation sites, actual allocations and bytes independently. Report
stack or frame peaks, analysis time, peak resident memory, native compilation,
binary size and runtime.

Exercise empty and boundary lengths, divergent paths, alias writes, growth,
copy, Take, replacement, duplicate and missing keys, escaped addresses and
early failure. Use native counters for lifecycle effects. Force fallback with
unknown calls, excessive bounds and exhausted analysis. Repeat generation
from the same checked program and test retained multi-module inputs without
replaying static effects.
