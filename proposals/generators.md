# Synchronous generators

**Status** · Draft

## Summary

A parser walking nested arrays can produce one event at a time. A consumer
may stop after reading the first two numbers, before a malformed suffix.
Compare a suspended producer with an explicit cursor and a callback that
passes a stop signal back through the parser.

## Context

Carven 0.2.0 supports [loops](../docs/language/control.md) over ranges,
arrays, vectors, slices and text character views. An async operation
completes once. A synchronous generator would retain its position between
requests from the same consumer.

## Design

### Construction and advancement

The example shows proposed syntax. `Generator`, `yield` and `next` here
describe a candidate interface.

```text
fn numbers(limit: i32) -> Generator<i32> {
    for value in 0..limit {
        yield value;
    }
}

var source = numbers(3);
let first = next(&source);
```

A `yield` in the function's own body identifies a producer. A function
that simply returns `numbers(3)` remains an ordinary function. Construction
evaluates the arguments once and retains the inputs needed later. The
first request starts the body. Each request runs synchronously until an
item, completion or failure is available.

| State | Next request | If the owner is dropped |
| --- | --- | --- |
| Unstarted | Enter the body | Release inputs |
| Suspended | Resume after the last yield | Release initialized locals and inputs |
| Running | Reject reentry | Reject destruction during the active request |
| Finished or failure delivered | Return the end marker | No producer state remains to release |

An item containing `()` is distinct from the end marker. Reaching the end
of the function or executing `return;` completes the sequence. Closing a
suspended producer releases resources without running the remaining body.

### Ownership across suspension

Keep a single owner of the right to advance and close. Transferring it
preserves the addresses and borrowing relationships of live state. Read
inputs retain the required backing, Write inputs retain their places and
Take inputs become owned by the producer.

A local slice formed *after* the first request may still be needed after
a yield. Keep its source alive and prevent invalidating writes between
requests. Check writes to external holders as well. A producer must never
leave such a holder referring to a local that dies at the next request.

Start with independently owned items. A caller can retain the first item
after requesting the second or destroying the producer. If delivery takes
a local, require reinitialization before the producer reads it again.

### Failure and early exit

A wrapper may fail while constructing the producer. A parser error discovered
later belongs to advancement. The proposed `Generator<T, throw E>` exposes
that failure set on `next(&source)?`. Deliver a failure once and release all
active state. A later request observes the end.

An infallible loop could consume a producer and close it on every exit.
For a fallible producer, use explicit advancement to show where recovery
occurs. A consumer taking zero items closes an unstarted owner. A consumer
that takes a finite prefix must never request the next item to detect the
end. In particular, the malformed suffix in the parser example stays unread.

## Open decisions

- Does a representative parser become simpler than its cursor and callback
  versions? Count explicit states, stop checks and retained allocations.
  Evaluate the compatibility cost of reserving `yield` as a keyword.
- Which suspension points can the compiler check precisely enough to keep
  caller storage usable between requests? Compare direct uses, returned
  producers and nested forwarding.
- Can static execution use the same advancement and cleanup rules under its
  execution budget? Require known, admissible producer and callback bodies.
  Retain completed values only when they meet the existing freezing rules.

## Deferred work

Revisit borrowed items when copying dominates a measured workload. Define
which outstanding item prevents advancement or closure. Revisit recursive
delegation when nesting depth makes stack use a practical limit. Account for
every suspended owner on early exit.

## Validation

Trace construction, each delivered item, failure and destruction. Test an
unstarted owner, alternating producers, an early break, consumer failure,
transfer after suspension and a repeated request after failure. Reject
escaped local borrows, duplicate ownership and reentry.

Compare interpreted and native runs with the same requested prefix. Check
resource release exactly once at every exit. Measure stack depth, allocation,
dispatch and item copies against the cursor and callback versions, including
the case where the consumer stops immediately.
