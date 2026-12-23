# 异步工作流

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/async.md)

先启动一个异步操作，等待它返回结果，再试着同时等待多个操作。接下来，给操作设置超时，并尝试取消运行中的任务。

## 创建操作，再启动它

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

为什么先打印 `constructed`，再打印 `start 21`？调用 `load_count(21)` 时只会创建一个待执行的操作。执行到 `await pending`，函数体才开始运行。这个操作只能等待一次。

`yield_once` 让其他就绪任务有机会运行。耗时的同步计算会一直占用当前线程。

## 等待所有操作完成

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

这里把 `when_all` 导入为 `join`。返回的元组保留了各个参数的顺序和嵌套关系。`record_audit` 返回 `()`，用 `_` 忽略即可。程序输出 `2400 1400`。如果已经把一个操作保存为 `pending`，传给 `join` 时要写 `&&pending`。

## 选择结果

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

两个操作都让出一次执行机会。最先完成的操作抛出 `Unavailable`，其中的值是 12。`when_any` 会报告这次失败。`first_successful` 则继续等到有操作成功，返回第二个操作的下标 1 和结果 42。两个函数都会在返回前关闭子任务。

## 设定时限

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

零时限会直接选择 `Timeout`，不启动 `load`，所以结果是 -1。试试 `100ms`。操作完成前可能已到时限，取消和清理还需要时间。

## 等待子任务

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

`async let` 安排更新任务。`await child` 等待子任务完成对 `count` 的修改，最终计数为 1。

## 请求取消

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

任务把计数加一后让出执行机会。`cancel(worker)` 请求停止。任务观察到请求，在 `cancel_point` 接受取消。`wait_ready` 报告就绪和取消状态。`close` 结束子任务的生命周期，这时才能接管 `completed`。把 `let finished = &&completed;` 移到 `await close(worker);` 前面，运行 `carven check main.cv`，看看顺序为什么重要。

## 测试两个阶段

保存为 `main.cv`，执行 `carven test main.cv`。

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

把文件替换成下面的代码，再运行 `carven test main.cv`。这次报告显示有一项静态测试，运行时测试为零项。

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

## 通过内存传递字节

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

通道一次能容纳一条消息。关闭通道后，接收方仍能读出已经排队的字节。编译器在编译期执行 `transfer`，程序在运行时打印 `42`。如果队列为空而通道仍然开着，就需要另一个任务发送消息或关闭通道。

[全部课程](README.md) · 下一课 [调用 C++ 与导出接口](interop.md)
