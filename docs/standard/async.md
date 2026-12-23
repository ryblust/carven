# Async operations, time, and channels

[Standard library](README.md) · [std::async](api/async.md) · [std::time](api/time.md) · [std::channel](api/channel.md) · [std::net](api/net.md) · [中文](../zh/standard/async.md)

Calling an `async fn` creates a cold operation. Import `Operation` from `std::async` to name a type such as `Operation<i32>`. `await` runs it and observes its result. Use `async let` to start a child that can progress while its parent waits for another operation. Keep borrowed inputs alive until the work finishes.

```carven run
import std::channel using ByteChannel;

private const async fn send(queue: ByteChannel) {
    assert(await queue.send(&&[42u8]));
    queue.close();
}

private const async fn read_one() -> u8 {
    let queue = ByteChannel::new(1);
    async let writer = send(queue);
    let message = await queue.receive();
    await writer;
    return match message {
        .Data(bytes) => bytes.first(),
        .End => 0,
    };
}

const answer = await read_one();
println(answer);
```

## Bounded messages

This program computes `42` at compile time. The producer and consumer share a queue with room for one message. Capacity counts messages and must be positive. The consumer can suspend because another task can supply input. If every task is waiting for an internal event that none can produce, execution cannot progress.

`send` transfers a byte vector and waits for space. It returns false if the channel closes before delivery. `receive` returns `.Data(bytes)`, then `.End` once a closed queue drains. `try_receive` can also return `.Pending`. `try_send` takes its input even when it returns false because the queue is full or closed.

## Combine cold operations

Pass fresh operations or transfer a named operation with `&&op`. The result is another cold operation. Its failures include those declared by the inputs.

| Call | Result |
| --- | --- |
| `when_all(a, b)` | Tuple of successful values in input order. A failure requests cancellation of siblings |
| `when_any(a, b)` | First terminal outcome. Success returns `(index, value)` |
| `first_successful(a, b)` | First successful `(index, value)`. If none succeeds, forward the first selected failure, or cancellation if all cancelled |

The two selection calls require at least one input and a common success type. Indices start at zero. All children close before the group delivers its result.

## Observe and cancel children

`await wait_ready(a, b)` borrows active lexical children and returns `(index, cancelled)`. Already completed children have priority in argument order. A false cancellation flag can indicate either success or a declared failure. Await the selected child to receive that outcome. Use `await close(child)` to request cancellation, drain the child and discard its result.

`cancel(child)` requests cancellation. `cancel_requested()` observes the current task's request. Await `cancel_point()` to accept cancellation, `yield_once()` to give other tasks a turn, or `checkpoint()` to check cancellation before and after yielding.

## Time and deadlines

`Duration` holds signed `i64` nanoseconds. Use literals such as `250ms` or checked scaling with `milliseconds(n)?`. `TimePoint::now()` samples a monotonic clock. `duration_since` computes a signed difference. `sleep` takes an interval and `sleep_until` takes a point.

`await timeout(work(), 100ms)?` adds `Timeout` and `TimeRangeError` to the protected operation's failures. A nonpositive interval times out before work starts. Cleanup of noncooperative work can extend past the deadline.

## TCP host boundary

A native host supplies `NetConnectionView`. Keep its connection and event source alive until pending work closes. `read(view, limit)` needs a positive byte limit and returns data or end. `write` consumes the buffer and returns the byte count, which can be short. Use `write_all` for a full transfer. `NetError` distinguishes a system error, closure, a conflicting operation, and lack of progress. A connection permits one pending read and one pending write. A second operation in the same direction reports `Conflict`. A nonempty `write_all` that cannot advance after a zero-byte write reports `NoProgress`.

The host includes `<carven/std/net/native.hpp>` and keeps `carven::standard::net::Network` and its `Connection` objects at stable addresses. Check `startup_error()` after construction. Finish pending writes before `shutdown_send()` and all operations before `close()`. See [C++ interop](../interop/README.md).
