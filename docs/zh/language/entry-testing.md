# 入口与测试

[文档](../README.md) · [本节目录](README.md) · [English](../../language/entry-testing.md)

用 `carven run` 或 `carven interpret` 运行程序时，程序必须有且只有一个入口。没有入口的模块也可以用 `carven check file.cv` 检查，或用 `carven compile` 生成 C++。检查时，编译器也会计算编译期声明的值。

## 选择入口

顶层可执行语句按源码顺序组成隐式入口。顶层 `let` 和 `var` 是这个入口的局部变量，模块中的函数不能捕获它们。顶层 `const` 声明和 `const` 块属于模块，不提供运行时入口。

也可以显式声明 `main`，需要时加 `async`。仅在模块内使用的入口可以标为 `private`。可见性控制其他 Carven 模块的名字查找，不影响入口选择。同一模块不能同时包含顶层可执行语句和显式 `main`。链接生成的 C++ 时为每个程序选择一个入口。

```carven run
private fn main(args) {
    for argument in args {
        println(argument);
    }
}
```

保存为 `main.cv` 后执行 `carven interpret main.cv -- alpha beta`，两行输出依次为 `alpha` 和 `beta`。`main` 可省略参数，或只写一个名字或 `_`，不能标注类型或访问方式。这个参数借用 `Vector<String>`，其中包含 `--` 后的参数，保留空参数，不含程序名。异步子任务结束前，参数向量一直有效。

要查看解释器进程自身的参数，可以用 `import std::process using arguments;` 导入函数，调用 `arguments()` 时要处理可能出现的 `ProcessError`。上例中，结果还包括 `interpret`、`main.cv` 和 `--`。

隐式入口可以推断外传失败。显式 `main` 必须声明外传的失败，私有入口也遵守这个规则。程序正常结束时会丢弃 `main` 的返回值，即使执行了 `return 7;`，进程退出状态仍为零。类型化失败逃出入口时，程序以非零状态退出，并在标准错误输出中报告类型和载荷。解释器还可以显示抛出位置与调用路径，原生程序报告源码入口位置。

## 定义并运行测试

```carven
private fn twice(n: i32) -> i32 => n * 2;

test "double a value" {
    check(twice(21) == 42);
}

const test "integer division" {
    require(1 / 2 == 0);
}
```

测试可以使用同模块的私有声明。省略名称时，运行器按源码位置识别测试。测试不能声明参数或失败契约，每项测试都要自行处理失败。

在工程中执行 `carven test`，可以指定产品名、测试目标名或用 `-g GROUP` 选择组。

执行 `carven test file.cv` 时，编译器先对该文件中的 `const test` 和 `const async test` 求值，再由解释器运行普通测试。`async test` 可以等待操作和启动子任务。运行器结束这些子任务后再运行下一项测试。

`carven check` 和 `carven interpret` 会对程序中必要的常量和 `const` 块求值，但会跳过测试。用 `carven compile --tests file.cv` 生成原生测试程序时，静态测试在编译期间执行，生成的运行器中没有对应的测试项。

## 条件与失败

| 调用 | 检查失败时 |
| --- | --- |
| `check(condition)` | 报告失败并继续当前测试 |
| `require(condition)` | 停止当前测试，运行器可以继续 |
| `fail()` | 无条件停止当前测试 |
| `assert(condition)` | 中止执行或使静态求值失败 |

前三项需要当前测试上下文，在辅助函数中调用时也一样。直接调用只计算一次布尔条件，仅在失败时计算可选的文本消息。`fail(message)` 总是计算消息。跳过的消息仍需通过类型检查。

从报告的首个 Carven 源码位置查找失败的操作。比较失败时还可能显示实际操作数。下标越界、整数除零等陷阱会终止执行。捕获分支可以处理声明的失败，不能从陷阱或测试停止中恢复。
