# 测试成功与失败路径

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/testing.md)

先验证订单总价，再检查函数遇到无效输入时会怎样处理。运行这些测试不需要定义 `main`。

## 验证成功结果

保存为 `totals.cv`。测试可以与函数写在同一个模块里，直接调用私有辅助函数。

```carven
fn total(price: i32, count: i32) -> i32 => price * count;

test "line total" {
    check(total(12, 3) == 36);
    check(total(12, 0) == 0, "zero quantity");
}

test {
    check(total(0, 5) == 0);
}
```

```sh
carven test totals.cv
```

解释器会运行两项测试，报告显示 `0 static` 和 `2 runtime`。试着把 `fn total` 改成 `const fn total`，把第一项测试的 `test` 改成 `const test`，让它在编译期执行。再运行同一条命令，报告会显示 `1 static` 和 `1 runtime`。

把 `36` 改成 `35`，看一看位置、失败的表达式和值，再恢复原来的预期。

试着写下 `check(false && total(12, 3) == 35);`。第一个条件为假，右边的函数没有执行。报告里的 `<not evaluated>` 表示这一步被跳过。

## 保护后续操作

把下面两项测试保存为 `main.cv`，运行 `carven test main.cv`。第一项测试特意用了一个空向量。

```carven
test "first sample" {
    let samples: Vector<i32> = [];
    require(!samples.is_empty(), "need at least one sample");

    check(samples[0] == 7);
    println("sample checked");
}

test "next case" {
    println("next test");
}
```

`check` 失败后，测试会记录失败并继续执行。这里如果继续，就会读取不存在的元素。用 `require` 检查向量是否为空，条件不满足时立即结束第一项测试，跳过 `samples[0]`。第二项测试仍会运行。如果只要进入某个分支就能判定测试失败，可以用 `fail`。

## 验证失败值

```carven
struct Invalid {
    value: i32,
}

fn positive(value: i32) -> i32 throw Invalid {
    if value <= 0 => throw Invalid { value };

    return value;
}

test "reject zero" {
    let rejected = try {
        positive(0)?;
        -1
    } catch {
        Invalid(error) => error.value,
    };

    check(rejected == 0);
}
```

运行 `carven test main.cv`。`catch` 取出被拒绝的输入，`check` 验证它是否为 0。把 `positive(0)` 改成 `positive(1)`。这次调用成功，`rejected` 的值变为 −1，因此测试失败。测试必须处理所有可能向外传递的失败。

## 区分程序不变量和测试预期

```carven
fn bounds(values: [i32]) -> (i32, i32) {
    assert(!values.is_empty(), "bounds needs at least one sample");
    var (lower, upper) = (values[0], values[0]);
    for value in values {
        if value < lower => lower = value;
        if value > upper => upper = value;
    }
    return (lower, upper);
}

test "mixed signs" {
    check(bounds([7, -2, 4]) == (-2, 7));
}

test "growing runtime batch" {
    var values: Vector<i32> = [7];
    values.push(-2);
    values.push(4);

    check(bounds(values) == (-2, 7));

    let removed = values.remove(1);
    check(removed == -2);
    check(bounds(values) == (4, 7));
}
```

`bounds` 会读取 `values[0]`，因此输入至少要有一个元素。`assert` 在每次调用时检查这个条件，条件不成立就终止执行。如果空输入是正常情况，应当让调用方有机会处理它。两个测试分别检查了正负数混合时的上下界，以及向量增删元素后上下界的变化。

## 运行原生工程测试

在包含 `build.cv` 的目录运行 `carven test`，构建并执行工程测试。[工程一课](build.md)会创建一个目标，测试放在它导入的模块中。

[全部课程](README.md) · 下一课 [编译期准备](constants.md)
