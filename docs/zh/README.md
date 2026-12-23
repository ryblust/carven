# Carven 中文文档

[English](../README.md) · [安装与编辑器](toolchain/install.md) · [第一个程序](learn/first-program.md)

用 Carven 可以运行脚本、构建原生应用，也可以编写供 C++ 调用的库。第一次使用时，可以先运行下面的小程序，再试试[示例工程](guides/examples.md)。

[安装 Carven](toolchain/install.md) 后，把下面的程序保存为 `hello.cv`。

```carven run
const fn doubled(n: i32) -> i32 => n * 2;

const answer = doubled(21);
println(answer);
```

在 `hello.cv` 所在的目录打开终端。先用 `carven interpret hello.cv` 解释执行，再用 `carven run hello.cv` 构建并运行原生程序。两次都应输出 `42`。

## 编写程序

| 文档 | 适合做什么 |
| --- | --- |
| [教程](learn/README.md) | 运行示例，修改程序并验证结果 |
| [语言参考](language/README.md) | 查语法、类型、所有权、静态执行和失败契约 |
| [标准库](standard/README.md) | 按任务找到操作、导入方式和用例 |
| [工具链](toolchain/README.md) | 配置编辑器，构建、检查、测试和格式化工程 |
| [C++ 互操作](interop/README.md) | 调用 C++ 函数，或在 C++ 中使用生成的接口 |
| [宿主与热更新](interop/hosting.md) | 在运行中的应用里加载和替换逻辑 |

## 参与开发

[编译器架构](compiler/README.md)介绍源码怎样经过分析、解释和 C++ 生成。[开发指南](development/README.md)介绍自举、测试与贡献流程。设计新功能时可以查阅[设计原则](development/principles.md)和[路线图](development/roadmap.md)。
