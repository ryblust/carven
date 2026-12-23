# 构建与分析脚本

[标准库](README.md) · [std::build](../../standard/api/build.md) · [std::compiler](../../standard/api/compiler.md) · [std::analysis](../../standard/api/analysis.md) · [工具链](../toolchain/README.md) · [English](../../standard/tools.md)

## 描述工程

将脚本保存为 `build.cv`，把程序放在 `src/main.cv` 中。在工程目录执行 `carven query build.cv` 查看计划，或执行 `carven run hello` 构建并运行程序。

```carven
import std::build using project;

project({
    targets: [
        { name: "hello", sources: ["src/main.cv"], ... }
    ],
    ...
})?;
```

`BuildPlan` 是普通数据。目标取决于配置时，可用函数和循环组装。`project(plan)` 将计划提交给构建宿主。工程命令指定动作。直接解释脚本时使用计划的默认配置，未修改时为 `Debug`。脚本自行处理参数。独立原生程序需要构建宿主才能执行构建动作。

- `BuildTarget` 可描述可执行程序、静态库或源码库。以入口文件为根发现 Carven 导入，显式列出额外的独立源码、原生输入和依赖。`source_files` 支持文件列表和目录树，语言筛选仅用于目录树。
- `BuildPlan.tests` 保存独立的 `TestTarget` 声明。产品测试沿所选目标的导入发现。显式列举用例时采用该列表。`disabled` 排除自动选择，仍可显式指定。
- `BuildProfiles` 分别指定调试与发布配置，`BuildOptions` 携带原生设置和输入。通用配置放在计划中，专用配置放在目标中。用 `LinkLibrary::Hosting` 链接配套的 Hosting 归档。

| 模块 | 用途 |
| --- | --- |
| [std::build.project](../../standard/api/build.project.md) | 解析一次计划，查询输出，执行选定的构建、测试和程序 |
| [std::build.command](../../standard/api/build.command.md) · [std::build.arguments](../../standard/api/build.arguments.md) | 识别工程命令，解析显式参数列表 |
| [std::build.actions](../../standard/api/build.actions.md) · [std::build.clean](../../standard/api/build.clean.md) | 运行源文件或工程命令，清理独立程序产物 |

## 使用生成的 C++

`std::compiler` 的 `compile(sources, destination)?` 返回 `Compilation`。根据本次返回的产物、头文件搜索目录和原生编译单元选择文件。目录中可能还留有之前生成的文件。`CompilerError` 保存消息和诊断。

- [std::compiler.installation](../../standard/api/compiler.installation.md) 定位工具链和 C++ 驱动。[std::compiler.paths](../../standard/api/compiler.paths.md) 提供头文件搜索目录，[std::compiler.path](../../standard/api/compiler.path.md) 检查模块标识符。
- [std::compiler.providers](../../standard/api/compiler.providers.md) 提供原生实现的源码、头文件和系统库依赖。
- [std::compiler.link](../../standard/api/compiler.link.md) 描述系统库。[std::compiler.timing](../../standard/api/compiler.timing.md) 标记阶段的开始和结束。

## 分析工程

用 `Project::open(directory)?` 打开分析会话。每次查询时指定工作量上限，再用 `await` 等待结果。

要查当前工具链的标准库，调用 `await project.standard(work)?`。返回结果包含公开声明和诊断码。每条声明都带有签名，有说明时还会附上原文。看 `kind` 就能区分接收者方法（`method`）和关联函数（`associated`）。诊断条目包含编译器使用的代码、标题和类别。

要分析工程自己的源码，可以继续使用同一个会话。

1. `scan` 返回快照。`scan_profile` 选择配置。`scan_documents` 为工程已知的文件整体替换未保存的修改。
2. 检查 `Coverage`。结果受限或不完整时，不能据此断定查询项不存在。用当前修订标识调用 `inspect`，按输入顺序获取各位置结果。重新扫描后切换到新的修订标识。
3. `preview_edits` 在内存中检查拟议修改。用 `validate_entries` 或 `trace_entries` 检查选定的入口。`source_impact` 比较源码快照，`semantic_impact` 比较语义分析结果。
4. 正常结束时等待 `close()`。取消进行中的请求后，等待 `abort()` 丢弃数据流并回收子进程。
