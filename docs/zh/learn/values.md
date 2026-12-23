# 命名与更新值

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/values.md)

订单里原本有两件商品。单价不变，再加一件，看看小计会变成多少。

```carven run
let unit_price = 12;
var quantity = 2;
quantity += 1;
const tax_percent: i32 = 5;
let subtotal = unit_price * quantity;
println(subtotal, tax_percent);
```

程序输出 `36 5`，表示小计为 36，税率为 5%。

- 用 `let` 定义单价，之后不能修改。
- 用 `var` 定义数量，之后可以用 `quantity += 1;` 把数量加一。
- 用 `const` 定义税率，编译时就能确定它的值。

把 `var` 改成 `let`，运行 `carven check main.cv`，看看哪一行试图修改数量。

## 选择类型

没有指定类型时，整数字面量通常是 `i32`，小数字面量通常是 `f64`。也可以在变量名后写明类型。这里 `count` 的类型是 `u8`，可表示 0 到 255 之间的整数。要转换已有值的类型，可以用 `as`。

```carven run
let count: u8 = 12;
let total = count as i32;
let fraction: f32 = 1.5;
println(count, total, fraction);
```

为什么 `1 / 2` 有时得到零？比较下面的 `half` 和 `ratio`。前者做整数除法，舍去小数部分。后者标明了 `f64`，即使加了一对括号，两个字面量也都按浮点数处理。

```carven run
let half = 1 / 2;
let ratio: f64 = (1 / 2);
println(half, ratio, 1.2 * 2, 2 * 1.2);
```

程序输出 `0 0.5 2.4 2.4`。看最后两次乘法，小数写在左边和右边都可以。

在末尾加上 `let one = 1;` 和 `println(one / 2, (one as f64) / 2);`。变量 `one` 已经是 `i32`，要得到 `0.5`，就得在**除法之前**转换类型。等到算出 `half` 再转换，得到的仍是零。

## 先检查范围再转换

```carven run
let small: u8 = 250;
let wrapped = small + 10;
const folded: u8 = 250 + 10;
println(wrapped, folded);
```

两个加法的结果都是 `4`。数学上的和是 260，超出了 `u8` 的范围，回绕后只剩 4。加法或缩窄类型前，要先确认结果在允许的范围内。直接把字面量 `300` 赋给 `u8` 会报错。整数除以零会终止执行。

## 一次给两个值起名

```carven run
var (unit_price, quantity) = (1200, 3);
quantity += 1;
println(unit_price * quantity);
```

`(1200, 3)` 是一个元组。这里一次给两个值起名，`var` 表示两个变量都能修改。只需要其中一个值时，把另一个名字写成 `_` 即可。程序仍会计算被丢弃的值。

[全部课程](README.md) · 下一课 [分支与循环](control.md)
