# Async workflows

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/async.md)

Start an asynchronous operation, wait for its result and combine it with other operations. Then try a timeout and cancel a running task.

## Create an operation and start it

```carven run
import std::async using yield_once;

async fn load_count(value: i32) -> i32 {
    println("start", value);
    await yield_once();
    return value;
}

async fn main() {
    let pending = load_count(21);
    println("constructed");
    println(await pending);
}
```

Why does `constructed` appear before `start 21`? Calling `load_count(21)` creates a pending operation. The function body starts at `await pending`. You can await the operation only once.

The call to `yield_once` gives other ready tasks a chance to run. A long synchronous calculation keeps the thread busy.

## Join independent results

```carven run
import std::async using { when_all as join, yield_once }

async fn subtotal(price: i32, quantity: i32) -> i32 {
    await yield_once();
    return price * quantity;
}

async fn record_audit() {
    await yield_once();
}

async fn main() {
    let (amount, _, (second, third)) = await join(
        subtotal(1200, 2),
        record_audit(),
        join(subtotal(300, 3), subtotal(500, 1))
    );
    println(amount, second + third);
}
```

This program imports `when_all` as `join`. The result is a tuple with the same order and nesting as the arguments. The audit returns `()`, which `_` discards. The output is `2400 1400`. If you’ve already saved an operation as `pending`, pass it to `join` as `&&pending`.

## Choose a result

```carven run
import std::async using { when_any, first_successful, yield_once }

struct Unavailable {
    value: i32,
}

async fn candidate(value: i32, available: bool) -> i32 throw Unavailable {
    await yield_once();
    if !available => throw Unavailable { value };
    return value;
}

async fn main() throw Unavailable {
    try {
        let (index, value) = await when_any(candidate(12, false), candidate(42, true))?;
        println("first completion:", index, value);
    } catch {
        Unavailable(error) => println("first result unavailable:", error.value),
    }

    let (index, value) = await first_successful(candidate(12, false), candidate(42, true))?;
    println("first success:", index, value);
}
```

Both candidates yield once. The first to finish reports `Unavailable` with the value 12. The call to `when_any` reports that failure. The call to `first_successful` waits for a success and returns the second candidate’s index (1) and value (42). Both functions close their child tasks before returning.

## Set a deadline

```carven run
import std::time using { sleep, timeout, TimeRangeError, Timeout }

async fn load() -> i32 throw TimeRangeError {
    await sleep(50ms)?;
    return 42;
}

async fn main() throw TimeRangeError {
    let result = try {
        await timeout(load(), 0ms)?
    } catch {
        Timeout(_) => -1,
    };
    println(result);
}
```

A zero timeout selects `Timeout` without starting `load`, so the result is -1. Try `100ms`. The deadline can expire before the operation finishes. Cancellation and cleanup may take additional time.

## Wait for a child

```carven run
import std::async using yield_once;

async fn update(&count: i32) {
    await yield_once();
    count += 1;
}

async fn main() {
    var count = 0;
    async let child = update(&count);
    await child;
    println(count);
}
```

`async let` schedules the update. After `await child`, the child has finished writing to `count`. The final count is 1.

## Request cancellation

```carven run
import std::async using { cancel, cancel_requested, cancel_point, yield_once, wait_ready, close }

async fn count(&completed: i32) {
    while !cancel_requested() {
        completed += 1;
        await yield_once();
    }

    println("cancellation observed");
    await cancel_point();
}

async fn main() {
    var completed = 0;
    async let worker = count(&completed);
    await yield_once();

    cancel(worker);
    println("stop requested");

    let (_, cancelled) = await wait_ready(worker);
    println("cancelled", cancelled);
    await close(worker);

    let finished = &&completed;
    println("completed", finished);
}
```

The worker increments once and yields. `cancel(worker)` requests a stop. The worker observes it and accepts cancellation at `cancel_point`. `wait_ready` reports readiness and cancellation. `close` finishes the child’s lifetime, so `completed` can now be taken. Move `let finished = &&completed;` before `await close(worker);` and run `carven check main.cv` to see why the order matters.

## Test both stages

Save this as `main.cv` and run `carven test main.cv`.

```carven
import std::async using yield_once;

async fn next(value: i32) -> i32 {
    await yield_once();
    return value + 1;
}

async test "child completes" {
    async let child = next(41);
    check(await child == 42);
}
```

Replace the file with this code and run `carven test main.cv` again. The report now shows one static test and zero runtime tests.

```carven
import std::async using { when_all, yield_once }

const async fn next(value: i32) -> i32 {
    await yield_once();
    return value + 1;
}

const test "joined results" {
    let (first, second) = await when_all(next(20), next(21));
    check(first == 21);
    check(second == 22);
}
```

## Pass bytes through memory

```carven run
import std::channel using ByteChannel;

private const async fn transfer() -> u8 {
    let queue = ByteChannel::new(1);
    assert(await queue.send([42]));
    queue.close();
    return match await queue.receive() {
        .Data(bytes) => bytes[0],
        .End => 0,
    };
}

const result = await transfer();
println(result);
```

The channel holds one message at a time. Closing it still lets the receiver read a byte already in the queue. The compiler runs `transfer` at compile time, and the program prints `42` at runtime. If the queue were empty and the channel still open, another task would need to send a message or close the channel.

[All lessons](README.md) · Next [Call C++ and export an interface](interop.md)
