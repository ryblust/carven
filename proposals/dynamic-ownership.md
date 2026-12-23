# Dynamic ownership and allocation

**Status** · Draft

## Summary

A Carven caller should be able to open a connection, lend it to an operation
and release it exactly once. The first design question is how the compiler can
check those relationships for a native resource. A general object owner, shared
ownership and a configurable allocator each need a separate use case.

## Design

### NET-02 — Source-owned TCP resources

The first client would connect to a literal IPv4 address and port. Today the
host supplies a stable `Network` and `Connection`. A Carven `NetConnectionView`
borrows the connection. The native connection has deleted copy and move
constructors. A transferable handle must keep the connection and its event
source alive at stable addresses.

| Transition | Required behavior |
| --- | --- |
| Connect | Create a cold operation. Publish one owner on success. Release a pending socket on failure or cancellation. |
| Transfer | Take the complete owner and invalidate its source. Reject copying, including through an enclosing record or closure. A live view or operation that needs the owner prevents transfer. |
| Create a read or write | Retain the owner through the view. Dropping an unstarted operation releases the borrow without performing I/O. |
| Use the connection | Allow one read and one write together. A second operation in the same direction reports `Conflict`. Preserve short writes. Cancellation must finish provider and buffer access before releasing the borrow. |
| Close | Cancel and drain pending work before close. Native close reports `Conflict` while work is pending. Keep close idempotent. Reads and writes through any surviving view report `Closed`. |
| Destroy | Release a live socket once. No provider may still reach it. |

Select a way to declare native ownership capabilities and the backing retained
by each view. The compiler must propagate both through calls, projections,
aggregates and suspended work. Hiding a pointer in a record provides no such
evidence. Decide whether close consumes the owner or changes its state through
a checked access. Write access alone allows other aliases.

### Owning a separate object

The provisional `Unique<T>` holds one non-null object and forbids copying.
Moving the handle preserves the object's address and all existing borrow
restrictions. Destroying the live owner destroys its payload and releases
the allocation. Use a recursive node or another independently allocated
object to decide whether a general owner improves on a resource-specific
adapter.

A factory evaluates arguments in source order and constructs an immovable
payload in its final storage. Track allocated storage, successful construction
and responsibility for cleanup separately. On failure, release storage after
destroying only completed contents. An ordinary factory name gives no special
lifetime guarantees.

## Open decisions

- **Shared ownership.** Identify a consumer that needs multiple owners.
  A proposed `Shared<T>` copy retains the same object until final release.
  Require checked uniqueness or synchronization for mutation. Specify how
  outstanding borrows survive handle replacement. Weak references, cycles
  and cross-thread access need separate lifetime and synchronization rules.
- **Allocation policy.** Start with the platform allocator. A stateful policy
  must pair allocation and release across transfers, copies and native calls,
  meet alignment requirements and keep its state alive. An empty policy may
  share storage only when its address is unobserved. For recoverable failure,
  define an explicit fallible operation and say which inputs it consumed.

## Deferred work

### VEC-01 — Move-only Vector elements

Reopen when an application needs a growable collection of move-only values,
such as a runtime-sized batch of cold operations. Vector elements currently
exclude borrowed storage and operations. A general relaxation would need to
track the backing of every retained input through growth, extraction and
destruction.

Specify capabilities per operation. Copying and `from_slice` require copyable
elements. A transferring push, relocation during growth and whole-vector Take
have distinct requirements. Define cleanup for partial failure and admission
during static execution. Scheduling and cancellation belong to the operation
consumer.

## Validation

Run a loopback client with counters for socket acquisition, registration,
cancellation and release. Exercise failed connect, unstarted drops, simultaneous
read and write, same-direction conflict, repeated close and early return.
Reject copies and escaping views in Carven, including an operation returned
from a helper that owns its connection locally.

For each additional owner, verify alignment, transfer, destruction order and
final release with a C++20 consumer. Failure payloads must remain copyable.
If a shared owner is admitted in a failure, test rejected guards, handler
failure and rethrow while the original failure still owns its payload.
