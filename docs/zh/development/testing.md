# 验证修改

[文档](../README.md) · [本节目录](README.md) · [English](../../development/testing.md)

先写一个小例子，验证调用方能观察到的行为。如果编译器必须拒绝某种输入，找出触发错误的最小示例。核对拒绝原因和位置，再只改正出错的部分，确认修改后的示例能通过。

## 选择测试

| 要验证的问题 | 位置或命令 |
| --- | --- |
| 辅助函数能否维持局部不变量 | 所在模块的内联 `test` |
| 操作能否参与静态求值 | 用 `const test` 验证该阶段特有的行为 |
| 独立调用方能否使用标准库 | [标准库调用示例](../../../tests/standard/)，测试放在分发的 Craft 之外 |
| 语义分析或 C++ 生成是否改变 | `carven test -g compiler` |
| 源码发现和增量失效是否正确 | `carven test -g build` |
| 格式化和编辑器能否正确处理同一处修改 | `carven test -g format` 和 `carven test -g editor` |
| 原生调用方能否观察到约定的结果 | `carven test -g interop` 和[外部工程](../../../tests/integration/) |

在同一进程中成批运行相关用例。验证命令行、退出码、安装、链接器、终端或进程隔离时，单独启动进程。返回值、修改和所有权用正向断言验证。结构化诊断核对错误码和相关源码范围。检查呈现效果时再断言具体文案。

## 按职责找测试

[根构建计划](../../../build.cv)把 `tests/analysis`、`tests/execution` 和 `tests/host` 纳入编译器检查。其中 `host` 验证解释器的原生绑定和等待行为。独立的 `tests/hosting` 用 C++ 程序嵌入 Carven。`tests/standard` 从调用方验证标准库。

[外部工程](../../../tests/integration/README.md)使用安装后的 [CMake](../../../cmake/) 和 [Xmake](../../../xmake/) 适配文件。[测试驱动](../../../tests/run.cv)负责原生套件、生成程序及安装验证。输入样本放在 `tests/fixtures`，共用的测试辅助代码放在 `tests/support`。

## 复现与验收

在仓库根目录依次运行以下命令，先执行编译器测试组，再缩小到 `cpp-codegen` 套件，最后单独运行其中的 `pipeline` 用例。

```sh
carven test --release -g compiler
carven test --release cpp-codegen
build/release/bin/cpp-codegen.test build/release/bin/carven pipeline
```

验证语言特性时，对照它支持的执行方式，检查编译期、解释执行和原生程序的行为是否一致。检查产品、工具、Craft、示例、测试及内嵌源码中的用法。只有当测试依赖特殊写法时才保留它。检查输入过程中的补全、悬停、导航、无关错误之后的诊断和撤回后的恢复。

[完成自举](README.md)后，在仓库根目录运行 `build/release/bin/carven interpret tests/run.cv`。原生代码变更还应在安装 clang-tidy 后运行 `carven run --release scripts/review/tidy.cv -- --all --release --warnings-as-errors`，并用独立的调用程序验证公开头文件。

## 测量性能变化

在 [benchmarks](../../../benchmarks/) 目录运行 `carven interpret run.cv -- --help`。固定工具链、处理器、输入、构建配置和并发上限。先确认两边得到相同的结果或拒绝原因。交替测量两版，分别报告首次运行、预热后再次运行和编辑后的耗时。同时记录内存、代码体积和编译成本。在完整任务中复核局部收益。

用同一份程序重复测量，先看测量本身的波动。若差异与波动相近，增加轮数，并报告无法区分的结果。`compiler` 的单次自举和首次构建可以用来定位耗时，判断回归还需要独立复测。

跨语言比较要说明调度、分配和输入转换是否计时。例如异步基准的 `join2` 中，Tokio 每轮创建两个独立任务，Carven 和 C++ 直接组合两个操作。这个数字反映两种调度方式的总成本，不能用来比较语言本身的快慢。

## 保留可复现的记录

记录对比的版本、机器、工具链、选项、完整命令、输入和预期结果。说明测量结果及其适用范围。失败用例和日志与实验一起保存，在对应指南中保留结论和可复现的小例子。
