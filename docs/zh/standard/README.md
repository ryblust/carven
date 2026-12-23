# 标准库

按任务选择指南，了解操作的用法和成本。点击模块名查阅公开声明。中英文指南共用一份签名表。

| 任务 | 模块 |
| --- | --- |
| [解析数字、查询类型与检查结果](values.md) | [core](../../standard/api/core.md)、[meta](../../standard/api/meta.md)、[testing](../../standard/api/testing.md) |
| [处理文本与 UTF-8](text.md) | [ascii](../../standard/api/ascii.md)、[utf](../../standard/api/utf.md) |
| [存储、查找、排序与批处理](collections.md) | [collections](../../standard/api/collections.md)、[order](../../standard/api/order.md)、[parallel](../../standard/api/parallel.md)、[simd](../../standard/api/simd.md) |
| [读写结构化数据](data.md) | [json](../../standard/api/json.md)、[toml](../../standard/api/toml.md) |
| [读文件、写输出与运行命令](io.md) | [io](../../standard/api/io.md)、[fs](../../standard/api/fs.md)、[process](../../standard/api/process.md) |
| [协调任务与传输字节](async.md) | [async](../../standard/api/async.md)、[time](../../standard/api/time.md)、[channel](../../standard/api/channel.md)、[net](../../standard/api/net.md) |
| [构建与分析工程](tools.md) | [build](../../standard/api/build.md)、[compiler](../../standard/api/compiler.md)、[analysis](../../standard/api/analysis.md) |

## 使用声明

通过模块路径指定名称的来源。只需导入要在源码中写出的名称。下面的程序直接匹配 `find` 返回的 `Lookup`，无需写出它的类型名。

```carven run
import std::utf using find;

match find("apple", "p") {
    .Found(index) => println(index),
    .Missing => println("missing"),
}
```

程序输出 `1`。要显式声明结果类型，先写 `import std::collections using Lookup;`，再写 `let result: Lookup<usize> = find("apple", "p");`。

核心类型、`assert`、`addressof` 和四个打印函数默认可见。[测试操作](../language/entry-testing.md) `check`、`require`、`fail` 也无需导入，但只能在测试上下文中调用。使用 `swap`、`meta`、`Operation` 和 SIMD 类型等名称时需要导入。关联函数写作 `Type::factory(...)`，方法写作 `value.method(...)`。

## 阅读签名

模块页按声明分组。缩进行列出字段、枚举成员和方法。通过源码链接查看函数体，内置操作的调用形式见对应指南。

- `self` 读取接收者，`&self` 需要可写的接收者，`&&self` 消耗接收者。传递普通实参时，用 `&name` 表达写入，用 `&&name` 转交具名值。
- `[T]` 借用元素，`Vector<T>` 拥有元素。使用视图期间保持所有者有效，在可能使视图失效的修改前结束使用。
- `throw` 列出可恢复的失败。可用 `?` 传播，或在本地处理。调用 `pop` 等操作前应先确认向量非空。
- `const fn` 可以参与静态执行。当前宿主还需要提供对应操作，并允许访问所需的外部输入。

[教程](../learn/README.md) · [语言](../language/README.md) · [工具链](../toolchain/README.md) · [C++ 互操作](../interop/README.md) · [English](../../standard/README.md)
