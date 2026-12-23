# 分支与循环

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/control.md)

先根据库存数量显示“有货”或“缺货”，再用循环把多个数量加起来。

## 选出一个值

```carven run
let quantity = 3;
let label = if quantity > 0 { "in stock" } else { "empty" };
println(label);
```

比较表达式 `quantity > 0` 的结果是一个布尔值（`bool`）。程序只执行其中一个分支，把分支最后一个表达式的值赋给 `label`。把数量改成 0，输出就会从 `in stock` 变为 `empty`。

分支里只有一条语句时，可以把它写在 `=>` 后面。下面的函数遇到负数时直接返回 0。[下一课](functions.md)会介绍函数的写法。

```carven run
fn clamp_count(value: i32) -> i32 {
    if value < 0 => return 0;
    return value;
}

println(clamp_count(-3), clamp_count(12));
```

花括号内的 `let price` 先读取外面的单价，再给新变量赋值。块内打印的是新单价 `15`，离开这个块后，打印的仍是原来的 `12`。

```carven run
let price = 12;

if price < 20 {
    let price = price + 3;
    println(price);
}

println(price);
```

## 用范围计数

```carven run
var total = 0;

for value in 1..5 {
    total += value;
}

println(total);
```

两个循环都从 1 加到 4，结果为 10。`1..5` 不包含 5，`1..=4` 包含 4。创建 `values` 之后再修改 `end`，已经保存的范围保持不变。

```carven run
var end = 4;
let values: Range<i32> = 1..=end;
end = 8;

var total = 0;
for value in values {
    total += value;
}
println(values, total);
```

这里 `code.byte_length()` 返回 `usize`，因此循环下标也是 `usize`，依次取 0、1、2、3。

```carven run
let code = "A-17";
let positions = 0..code.byte_length();
println(positions);

for index in positions {
    println(index);
}
```

## 给分数分类

```carven run
let score = 85;
let label = match score {
    ..0 => "invalid",
    0..60 => "retry",
    60..=100 => "pass",
    101.. => "invalid",
};
println(label);
```

`match` 按顺序检查各分支。试试 59、60、100 和 101。首尾两个分支覆盖 0 到 100 之外的值。

## 停止循环或跳过本轮

```carven run
var index = 0;

while index < 3 {
    println(index);
    ++index;
}

for var i = 0; i < 3; ++i {
    if i == 1 => continue;
    println(i);
}
```

第一个循环打印 0、1、2。第二个循环用 `continue` 跳过 1，仍会执行 `++i`。找到答案后，可以用 `break` 退出循环。

```carven run
var candidate = 1;

while {
    if candidate * candidate >= 20 => break;
    ++candidate;
}

println(candidate);
```

## 避免除以零

```carven run
let count = 0;
let enough = count != 0 && 100 / count >= 10;
let empty_or_enough = count == 0 || 100 / count >= 10;

println(enough, empty_or_enough);
```

即使 `count` 为 0，程序也能输出 `false true`。对 `&&` 来说，左边为假就能确定结果。对 `||` 来说，左边为真就能确定结果。因此这两处除法都不会执行。

[全部课程](README.md) · 下一课 [用函数组织计算](functions.md)
