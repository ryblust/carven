# Uninitialized storage and construction

**Status** · Draft

## Summary

A native reader may fill only a prefix of a buffer. A provider may need to
construct an immovable object at its final address. Both consumers need to
establish when storage contains a readable value and who must destroy it.
Compare a concrete adapter with reusable destination operations before
exposing raw storage to source programs.

## Context

Ordinary bindings already require initializers. Write accesses a live value
and Take transfers ownership. Generated C++ can already construct results in
place, delay initialization with `DeferredResult` and initialize tuple
elements directly. A harder case arises when one operand creates an immovable
object and a later operand can fail. Saving the first result in temporary
storage leaves no legal move into the final aggregate.

## Design

### Destination states

Track storage availability, object lifetime and value validity separately.

| State | Permitted use and cleanup |
| --- | --- |
| Empty | Reserve suitably sized, aligned storage. Construction can start without reading or destroying an old value. |
| Partial | Record each successfully constructed element. A failure destroys the completed prefix in reverse construction order. |
| Live | Allow ordinary access under the backing and alias rules. Identify one cleanup owner. |
| Consumed | After transfer or destruction, reject stale handles. Reuse requires a fresh lifetime. |

A managed slot could track the live state and destroy the payload automatically.
A raw slot could leave both duties to an adapter that already tracks progress.
Specify which transitions require runtime state. For each fact, identify the
destination, storage generation and range it covers. At a branch join keep only
facts valid on every continuing path. Account for writes through aliases,
callbacks, reentry and movement of the owner. Nonexclusive Write access cannot
by itself guarantee exclusive construction.

### Candidate consumers

- **Byte output.** A synchronous native call receives a bounded destination.
  Define the initialized prefix on success, short output and error. Check
  reported counts against capacity and state what the provider guarantees
  about writes and retention. Text conversion also requires UTF-8 validation.
- **Object output.** Construct a non-default-constructible or immovable payload
  at its final address. Specify who cleans up if the provider reports failure
  after construction. Keep access in place separate from extraction by value.
- **Sequence construction.** Advance the count only after an element succeeds.
  Establish the containing array's lifetime and the lifetime of each element.
  Transfer cleanup responsibility once the sequence is complete.

A modeled operation may establish completion on success. For opaque native
output, a proposed `assume_init` would assert lifetime, validity and cleanup
ownership. It would perform no construction or validation and extend no
borrow. Keep these assertions inside the adapter whenever it can establish
the preconditions for its callers.

### Execution and native realization

Use C++20 placement construction or `std::construct_at` where the constructor
permits it. Preserve direct prvalue construction for immovable results. End
live objects with the appropriate destruction operation. Handle recoverable
native exceptions before crossing a `noexcept` boundary.

For interpreted or static execution, model initialized elements explicitly
and preserve backing relationships. Never expose host uninitialized memory.
A generic builder needs sufficient evidence for each operation it uses.
Publishing a completed result additionally requires eligible typed contents,
valid backing and defined copy, transfer and cleanup. Decide separately
whether unfinished destinations or raw addresses may escape.

## Open decisions

- **OPEN-01 — Destination ownership.** Select a synchronous adapter. Compare
  its concrete API with a library wrapper over bounded compiler operations.
  Specify Copy, Take, alignment and address stability. Identify the additional
  consumers that would justify a public slot type.
- **OPEN-02 — Handoff and completion.** Given OPEN-01, compare scoped
  destinations with raw-address adapters. Show how completion evidence,
  surviving views and cleanup ownership behave on each exit.
- **OPEN-03 — Unchecked obligations.** Given OPEN-02, distinguish compiler
  checks from provider and caller assertions. Compare explicit operation names
  with a declaration or call-site marker. Keep known access and lifetime
  violations diagnosable.

## Deferred work

### DEFER-01 — Adopting existing byte representations

Reopen for a mapped-memory or interchange client that defines valid bit
patterns, alignment, extent, type eligibility, ownership and target support.
Identify how the native operation establishes object lifetime.

### DEFER-02 — Arbitrary partial structure construction

Reopen when a builder needs independent field construction. Supply success
and failure cases that require tracking individual fields beyond a prefix.

## Validation

Exercise empty, partial and full output, an excessive reported count, failure
at every element, zero iterations, joins, break, return and propagation. Check
uninitialized reads, premature Write, repeated construction, double destruction
and stale handles after movement or reentry. Mark which failures the adapter
must prevent and which the compiler can reject.

Use C++20 consumers with over-aligned, immovable and nontrivially destructible
objects. Record operand order, completed objects and cleanup on each exit.
Compare direct construction with default initialization followed by writes
where both are legal. Measure memory traffic, constructor calls, bookkeeping
and compilation cost separately.
