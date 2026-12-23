# 捕获状态与传递行为

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/closures.md)

想让函数记住一个倍数，或在多次调用之间共用一个计数器，可以用闭包。闭包是一种能捕获周围代码中已有变量的函数。

## 捕获快照

```carven run
var factor = 2;
let scale = [factor](item: i32) => item * factor;
factor = 10;
println(scale(21), factor);
```

创建闭包时，捕获列表 `[factor]` 复制了当时的值 2。后来 `factor` 改成了 10，`scale(21)` 仍然乘以 2，所以输出 `42 10`。要让多次调用共用一个计数器，可以用 `[&count]` 捕获它。

```carven run
var count = 0;
let advance = [&count]() {
    count += 1;
    return count;
};

println(advance(), advance(), count);
```

第一次调用把 `count` 加到 1，第二次加到 2。即使复制了 `advance`，副本修改的也是同一个计数器。使用闭包期间，`count` 必须仍然有效。

## 把行为传给函数

```carven run
fn apply(callback: fn(i32) -> i32, value: i32) -> i32 => callback(value);

let factor = 2;
let scale = [factor](item: i32) => item * factor;
println(apply(scale, 21), apply([](item) => item + 1, 21));
```

回调函数接受一个 `i32`，返回一个 `i32`。第一次调用把 21 翻倍，第二次在 21 上加 1，所以程序输出 `42 22`。第二个闭包没有用到外部变量，捕获列表 `[]` 是空的。

返回的闭包可以拥有捕获的值。这里 `copy` 拥有副本，`view` 借用原来的闭包。两次调用都得到 42。

```carven run
fn multiplier(factor: i32) => [factor](item: i32) => item * factor;

let scale = multiplier(2);
let copy = scale;
let view: fn(i32) -> i32 = scale;

println(copy(21), view(21));
```

## 只保留符合条件的读数

```carven run
fn select(values: [i32], accept: fn(i32) -> bool) -> Vector<i32> {
    var result: Vector<i32> = [];
    for value in values {
        if accept(value) => result.push(value);
    }
    return result;
}

let minimum = 20;
let enough = [minimum](value: i32) => value >= minimum;
let selected = select([18, 21, 32], enough);
println(selected.length(), selected[0]);
```

`select` 在筛选读数时借用回调，返回的向量保存筛选结果。下限为 20 时，向量里有 21 和 32。把下限提高到 30，就只剩 32。

## 改变结果类型

```carven run
fn apply<T, U>(value: T, callback: fn(T) -> U) -> U => callback(value);

let suffix = "!";
let label = [suffix](value: i32) => f"item {value}{suffix}";
println(apply(42, label));
```

这里 `T` 为 `i32`，`U` 为 `String`。试着让回调改为返回数字。

[全部课程](README.md) · 下一课 [测试成功与失败路径](testing.md)
