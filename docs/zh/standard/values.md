# 数值、反射与检查

[标准库](README.md) · [std::core](../../standard/api/core.md) · [std::meta](../../standard/api/meta.md) · [std::testing](../../standard/api/testing.md) · [English](../../standard/values.md)

## 解析数字并限定范围

先确定需要的数值类型，再调用该类型的 `parse` 函数。下面的程序把文本 `126` 解析为 `u16`，再用 `clamp` 把结果限制在 0 到 100 之间。程序输出 `100`。

```carven run
let count = u16::parse("126")?;
println(count.clamp(0, 100));
```

有符号和无符号整数的位宽可选 8、16、32、64，如 `i32` 和 `u32`。长度用 `usize`，与机器字长对应的有符号值用 `isize`。`f32` 和 `f64` 指定浮点精度。`bool` 表示真值，`char` 表示 Unicode 标量，`void` 表示没有返回值。核心类型还包括[文本](text.md)、[向量](collections.md)和表示 `0..count` 等范围的 `Range`。

- `T::parse(text)` 消费全部输入。整数使用十进制，仅有符号类型允许前置负号。空白、前置正号、语法错误或超出范围会产生 `NumberParseError::Invalid`。显式写出 `NumberParseError` 时从 `std::core` 导入。
- 浮点解析接受指数、无穷和 NaN。只允许有限值时检查 `x.is_finite()`。`abs()` 和 `sqrt()` 保留浮点类型。
- `min(other)`、`max(other)` 和 `clamp(low, high)` 保留数值类型。上下界须满足 `low <= high`。浮点最小值和最大值操作会传播 NaN。相等时保留接收者，包括零的符号。

## 查询值的信息

```carven run
import std::meta using { active_case, field, meta }

enum State { Ready, Busy }
struct Job { id: i32, state: State }

let job = Job { id: 42, state: .Ready };
println(active_case(job.state).name);
const for member in meta<Job>().fields {
    println(member.name, field(job, member));
}
```

`active_case(value)` 返回当前枚举成员的名称、从零开始的下标和载荷项数。`meta<T>()` 描述类型，包含分类 `kind`、字段 `fields` 和枚举成员 `cases`。静态循环的每次迭代可以使用不同的具体字段类型。

| 操作 | 结果 |
| --- | --- |
| `is_integer<T>()` | 判断是否为整数，包含 `isize` 和 `usize` |
| `supports<T>(.Equality)`、`.Copy`、`.Default` | 查询同类型相等比较、复制或默认构造能力 |
| `field(value, member)` 或 `field(value, index)` | 根据静态位置投影字段。能否写入取决于原存储位置 |
| 类型位置的 `meta<T>(i)` | 取得成员类型。`meta<E>(i, j)` 取得第 `i` 个枚举成员的第 `j` 项载荷类型 |
| `construct<T>(values)` | 按字段顺序从元组构造结构体 |
| `construct<E>(i, values)` | 用载荷元组构造第 `i` 个枚举成员。无载荷用 `()`，单项用 `(value,)` |

`addressof(x)` 借用位置供读取，`addressof(&x)` 请求写权限。从 `std::core` 导入 `swap` 后，使用 `swap(&a, &b)` 交换两个同类型的可写位置。交换同一位置时值保持不变。

## 报告测试结果

`assert(condition)` 检查程序不变量，断言失败时停止执行。在测试中，`check(condition)` 报告失败后继续执行，`require(condition)` 失败时停止当前测试，`fail()` 无条件报告失败。每种调用都可以在末尾附加一条消息。测试驱动可以用 `run_cases` 报告发现的测试名。返回真表示已完成发现。
