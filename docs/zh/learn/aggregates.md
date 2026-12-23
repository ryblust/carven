# 记录与集合

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/aggregates.md)

先用结构体记录商品的单价和数量，再用数组保存固定数量的数据，用向量收集不断增加的传感器读数。

## 表示一项商品

```carven run
struct Item {
    price: i32,
    quantity: i32,
}

fn total(item: Item) -> i32 => item.price * item.quantity;

let item = Item { quantity: 3, price: 12 };
println(total(item));
println(item);
```

`struct` 把相关的值组织成有名字的字段。初始化时，先写哪个字段都可以。程序先打印 `36`，再逐行列出 `item` 中每个字段的名字和值。

试试把初始值改成 `Item {}`，两个字段都会取默认值 0。写成 `Item { price: 12, ... }` 时，只有 `quantity` 取默认值。再给 `Item` 加一个字段，赋值后看看输出有什么变化。

保留最初的 `Item` 和 `total` 定义，用下面的代码替换文件的其余部分。这三处花括号都省略了 `Item`。编译器分别从 `sample` 的返回类型、`empty` 的类型标注和 `total` 的参数类型得知要创建什么。程序先输出 `0 36`，再输出 `10`。

```carven
fn sample() -> Item => { price: 12, quantity: 3 };

let empty: Item = {};
println(total(empty), total(sample()));
println(total({ price: 5, quantity: 2 }));
```

## 用数组保存一组数并求和

```carven run
let counts = [1, 2, 3];
var total = 0;

for count in counts {
    total += count;
}

println(total);
println(counts);
```

数组有三个元素。第一个是 `counts[0]`。循环把三个元素加起来得到 6。

## 表示不同情况

```carven run
enum Reply {
    Empty,
    Number(i32),
}

fn describe(reply: Reply) -> i32 => match reply {
    .Empty => 0,
    .Number(value) => value,
};

println(describe(Reply::Number(42)), describe(.Empty));
println(Reply::Number(42));
```

`Reply` 可以为空，也可以携带一个数字。`.Number(value)` 取出其中的数字，命名为 `value`。由于 `describe` 的参数类型是 `Reply`，调用时可以把 `Reply::Empty` 简写成 `.Empty`。

保留枚举，用下面的代码替换其余部分。这个版本遇到小于或等于零的数字时返回 −1。

```carven
fn describe(reply: Reply) -> i32 => match reply {
    .Empty => 0,
    .Number(value) if value > 0 => value,
    .Number(_) => -1,
};

println(describe(.Empty), describe(.Number(42)), describe(.Number(-3)));
```

`if value > 0` 这样的守卫可能不成立，最后一个分支处理剩余情况。给枚举加入 `Pair(i32, i32)`，检查缺了哪种模式，再补上计算两数之和的分支。

模式还能拆开记录和数组。这里输出 `7 0`。

```carven run
struct Batch {
    enabled: bool,
    counts: [i32; 2],
}

fn total(batch: Batch) -> i32 => match batch {
    { enabled: true, counts: [left, right] } => left + right,
    { enabled: false, ... } => 0,
};

println(total({ enabled: true, counts: [3, 4] }), total({ enabled: false, counts: [3, 4] }));
```

## 保存数量不定的读数

```carven run
var accepted: Vector<i32> = [];
for reading in [18, -3, 21] {
    if reading >= 0 => accepted.push(reading);
}

let first = accepted.remove(0);
println(first, accepted.length(), accepted[0]);
```

每次 `push` 都在末尾添加一个读数。`remove(0)` 返回 18，原来的第二个读数 21 移到下标 0。程序输出 `18 1 21`，依次表示移除的值、当前长度和剩下的读数。

不同类型的传感器可以用同样的记录结构，把读数类型作为参数 `T`。

```carven run
struct Reading<T> {
    sensor: i32,
    value: T,
}

let count = Reading<i32> { sensor: 101, value: 21 };
let voltage = Reading<f64> { sensor: 102, value: 3.3 };
println(count.value, voltage.value);
```

[全部课程](README.md) · 下一课 [读取、修改与转移值](ownership.md)
