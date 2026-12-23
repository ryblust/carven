# 关键字索引

[文档](../README.md) · [本节目录](README.md) · [English](../../language/keywords.md)

## 关键字索引

Carven 有 33 个保留关键字。变量、参数、字段、函数和类型都不能用它们命名，但[模块路径](modules.md)中可以使用。表格后面介绍的其他名字，有些只在特定位置有特殊含义，有些遵循普通的名字查找规则。

| 关键字                                        | 作用                                                                                        |
| --------------------------------------------- | ------------------------------------------------------------------------------------------- |
| `as`                                          | [显式类型转换](types.md)或[导入别名](modules.md) |
| [`async`](async.md)               | 声明异步函数、异步测试，或用 `async let` 启动子任务                                         |
| [`await`](async.md)               | 在所属执行上下文等待完成                                                                    |
| [`break`](control.md)       | 退出最近的循环                                                                              |
| [`catch`](failures.md)            | 处理匹配的类型化失败                                                                        |
| [`class`](aggregates.md)          | 声明带私有字段和操作的值类                                                                  |
| [`const`](constants.md)           | 声明常量、编译期函数与静态控制                                                              |
| [`continue`](control.md) | 进入循环的下一次迭代                                                                        |
| [`else`](control.md)           | if 未选中其他分支时的分支                                                                   |
| [`enum`](aggregates.md)           | 声明数值或载荷枚举                                                                          |
| [`export`](modules.md)            | 将声明公开给其他 Craft                                                                      |
| [`false`](lexical.md)             | 布尔假字面量                                                                                |
| [`fn`](functions.md)              | 声明函数或可调用视图类型                                                                    |
| [`for`](control.md)           | 遍历序列或执行带步进的循环                                                                  |
| [`if`](control.md)             | 条件分支、值分支与模式守卫                                                                  |
| [`import`](modules.md)            | 导入模块、C++ 头文件或原生函数                                                              |
| [`in`](control.md)            | 引入 for 的遍历源                                                                           |
| [`is`](control.md)                | 按兼容类型匹配模式                                                                          |
| [`let`](bindings.md)              | 声明不可重新赋值的运行时变量                                                                |
| [`match`](control.md)             | 按穷尽模式选择分支                                                                          |
| [`nullptr`](pointers.md)          | 空指针字面量                                                                                |
| [`private`](modules.md)           | 限制模块声明或类操作的可见性                                                                |
| [`rethrow`](failures.md)          | 重新抛出当前正在处理的失败                                                                  |
| [`return`](control.md)     | 从当前函数或 lambda 返回                                                                    |
| [`struct`](aggregates.md)         | 声明具名字段的值结构体                                                                      |
| [`test`](entry-testing.md)        | 声明运行时或编译期测试                                                                      |
| [`throw`](failures.md)            | 抛出失败或声明函数失败契约                                                                  |
| [`true`](lexical.md)              | 布尔真字面量                                                                                |
| [`try`](failures.md)              | 建立失败恢复范围或产生恢复结果                                                              |
| [`using`](modules.md)             | 选择导入的名字                                                                              |
| [`var`](bindings.md)              | 声明可更新的运行时变量                                                                      |
| [`while`](control.md)       | 执行带条件或无条件的循环                                                                    |

## 上下文关键字 self

`self` 在词法上是标识符。在类操作的首参数位置，这个名字选择接收者，必须省略类型标注：`self` 是 Read，`&self` 是 Write，`&&self` 是 Take。`fn read(self: Counter)` 会被拒绝，类操作的后续参数也不能命名为 `self`。在该参数列表之外，`let self = 2;` 等普通绑定和 `fn echo(self: i32) -> i32 => self;` 等自由函数参数合法。完整形式见[值类](aggregates.md)。

```carven run
class Counter {
    value: i32,
    fn create(value: i32) -> Counter => { value: value };
    fn read(self) -> i32 => self.value;
}

let counter = Counter::create(3);
println(counter.read()); // 3
```

## 其他特殊拼写

| 拼写                                          | 特殊含义出现的位置                                             | 离开该位置后                         |
| --------------------------------------------- | -------------------------------------------------------------- | ------------------------------------ |
| `cpp`                                         | `import(cpp)`、`export(cpp)` 与精确拼写的 `#[cpp]` 片段标记    | 普通标识符，例如 `let cpp = 3;`      |
| `r`、`f`、`c`                                 | 紧贴定界符的原始、插值与 C 字符串前缀                          | 普通标识符；空白会打断前缀邻接       |
| `_`                                           | 丢弃绑定与通配模式                                             | 丢弃变量不可引用；`_name` 是普通名字 |
| `i32`、`String`、`Vector`、`Range` | 标准模块默认提供的名字，别名仍指向同一类型                     | 声明、导入与类型参数可遮蔽           |
| `ptr`                                         | 指针类型语法；不能用作模块声明名、类型参数名或导入后的局部名字 | 普通运行时局部变量仍可使用该名字     |
| `println`、`assert` 等内建可调用值            | 普通查找在没有更近声明遮蔽时找到内建项                         | 可以被普通声明遮蔽                   |

在类型位置，`ptr` 必须带 `<...>` 类型形式；定义名为 `ptr` 的普通值绑定不会让 `ptr` 成为独立类型。

这些机制各有边界：具有上下文含义，不代表在所有位置都被保留，词法上是标识符也不保证每个声明位置都能使用该拼写。没有将 `if` 转义成变量名的语法。`new`、`delete`、`static` 仍是普通标识符。

## 关键字组合

同一个关键字可以参与多种语法形式。下表给出组合的查阅入口。

| 拼写                                      | 规则                                                                                                    |
| ----------------------------------------- | ------------------------------------------------------------------------------------------------------- |
| `const name = ...`                        | [常量声明](bindings.md)                                                               |
| `const fn`                                | [编译期函数](constants.md)                                                         |
| `const async fn`                          | [编译期异步函数](async.md)                                                   |
| `async let` / `cancel(child);`             | [子任务与取消](async.md)                                             |
| `await operation?`                        | [完成与失败传播](async.md)                                                   |
| `fn name<T, throw E>`                     | [参数化函数](functions.md)及[失败集合参数](failures.md) |
| `const name: T`（函数参数）               | [静态参数](functions.md)                                                           |
| `const if` / `const match` / `const for`  | [静态控制](functions.md)                                                           |
| `const { ... }` / `const "label" { ... }` | [常量块](constants.md)                                                               |
| `const test`                              | [编译期测试](entry-testing.md)                                                   |
| `async test` / `const async test`         | [异步测试](entry-testing.md)                                                       |
| `import(cpp)` / `export(cpp)`             | [原生函数边界](../interop/README.md)                                                                  |

## 内建名字与语法符号

`Operation`、`when_all` 是内建类型和操作，名字是从 `std::async` 导入的普通标识符；`async`、`await` 则是保留语法。`self` 在接收者位置具有上下文含义，`ptr<T>` 是有额外保留规则的结构化的类型语法。导入或别名不会改变这些语法规则。

哪些名字需要导入，见[标准模块与默认名字](modules.md)；签名与行为见[内建 API 参考](../standard/README.md)。

`&`、`&&`、`?`、`=>`、`..`、`..=` 是语法符号，不是关键字；其规则分别见[访问与所有权](ownership.md)、[失败契约](failures.md)、[函数](functions.md)和[运算符](operators.md)。类型拼写与可用类型见[类型与转换](types.md)。


从 `std::simd` 显式导入 SIMD 类型。
