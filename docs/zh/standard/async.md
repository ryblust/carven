# 异步操作、时间与通道

[标准库](README.md) · [std::async](../../standard/api/async.md) · [std::time](../../standard/api/time.md) · [std::channel](../../standard/api/channel.md) · [std::net](../../standard/api/net.md) · [English](../../standard/async.md)

调用 `async fn` 会创建尚未启动的操作。写出 `Operation<i32>` 等类型时，从 `std::async` 导入 `Operation`。`await` 执行操作并接收结果。使用 `async let` 启动子任务，父任务等待其他操作时它也可以推进。借用的输入应在操作完成前保持有效。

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

## 有界消息

程序在编译期算出 `42`。生产者与消费者共享一个可以容纳一条消息的队列。容量按消息数计，必须为正。消费者可以挂起，等待另一个任务提供输入。如果所有任务都在等待内部事件，又没有任务能产生该事件，执行就无法继续。

`send` 转交字节向量，等待空位。若交付前通道关闭则返回假。`receive` 返回 `.Data(bytes)`，关闭并排空后返回 `.End`。`try_receive` 还可返回 `.Pending`。`try_send` 即使因队列已满或关闭而返回假，也会接管输入。

## 组合尚未启动的操作

传入刚创建的操作，或用 `&&op` 转交具名操作。组合结果同样尚未启动，失败集合包括输入操作声明的失败。

| 调用 | 结果 |
| --- | --- |
| `when_all(a, b)` | 按输入顺序返回成功值元组。失败时请求取消其他任务 |
| `when_any(a, b)` | 最先结束的结果。成功时返回 `(下标, 值)` |
| `first_successful(a, b)` | 首个成功的 `(下标, 值)`。无成功时传播首个选中的失败，全被取消时传播取消 |

后两种选择操作至少需要一个输入，并要求成功类型相同。下标从零开始。组合操作会先结束全部子任务，再交付结果。

## 观察与取消子任务

`await wait_ready(a, b)` 借用当前作用域中的子任务，返回 `(下标, 是否取消)`。已有多个任务完成时按参数顺序选择。取消标记为假时可能成功，也可能有声明的失败。等待选中的子任务以接收结果。`await close(child)` 请求取消，等待任务结束并丢弃结果。

`cancel(child)` 请求取消子任务。`cancel_requested()` 查询当前任务是否收到取消请求。用 `await cancel_point()` 接受取消，用 `await yield_once()` 让其他任务运行，或用 `await checkpoint()` 在让出执行权前后检查取消。

## 时间与期限

`Duration` 以有符号 `i64` 记录纳秒数。可写 `250ms` 这样的字面量，或用 `milliseconds(n)?` 检查换算范围。`TimePoint::now()` 读取单调时钟，`duration_since` 计算有符号的时间差。`sleep` 接收时间间隔，`sleep_until` 接收时间点。

`await timeout(work(), 100ms)?` 在原操作的失败集合中增加 `Timeout` 和 `TimeRangeError`。非正间隔会在操作启动前超时。如果任务不配合取消，清理过程可能超过期限。

## TCP 宿主边界

原生宿主提供 `NetConnectionView`。在待处理操作结束前保持连接和事件源有效。`read(view, limit)` 要求正的字节上限，返回数据或结束。`write` 接管缓冲区并返回实际写入的字节数，可能只写入一部分。需要完整写入时用 `write_all`。`NetError` 区分系统错误、连接关闭、操作冲突与无进展。每条连接允许同时存在一个读操作和一个写操作。同方向的第二个操作报告 `Conflict`。非空的 `write_all` 因写入零字节而无法继续时报告 `NoProgress`。

宿主包含 `<carven/std/net/native.hpp>`，并保持 `carven::standard::net::Network` 及其 `Connection` 对象的地址稳定。构造后检查 `startup_error()`。调用 `shutdown_send()` 前先完成写入，调用 `close()` 前先完成全部操作。参见 [C++ 互操作](../interop/README.md)。
