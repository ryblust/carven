# 使用工具链

[文档](../README.md) · [English](../../toolchain/README.md)

[安装和配置 VS Code](install.md) · [命令参考](cli.md) · [工程与测试](projects.md) · [C++ 产物](artifacts.md)

| 想做什么 | 从哪里开始 |
| --- | --- |
| 直接试一小段程序 | `carven interpret hello.cv` |
| 检查文件及其导入 | `carven check hello.cv` |
| 构建并运行单文件原生程序 | `carven run hello.cv` |
| 管理多个目标 | 执行 `carven init demo`，进入 `demo`，依次运行 `carven query` 和 `carven build` |
| 找到声明、理解一次调用 | [搜索、检查与改名预览](inspect.md) |
| 看懂错误或应用建议 | [诊断与格式化](diagnostics.md) |
| 在已有 C++ 工程里构建产物 | [CMake 与 xmake](artifacts.md#外部构建) |

在包含 `build.cv` 的目录中执行工程命令。用 `carven help` 查看命令列表，用 `carven help run` 查看单个命令的参数。
