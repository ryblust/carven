# 工程与测试

[文档](../README.md) · [本节目录](README.md) · [English](../../toolchain/projects.md)

工程里的 `build.cv` 指定要构建哪些目标，以及从哪些文件开始编译。运行 `carven init demo`，进入 `demo` 目录。生成的构建计划只定义了一个可执行目标，源码列表里只需要写它的入口文件。

```carven
import std::build using project;

project({
    targets: [
        {
            name: "demo",
            sources: ["src/main.cv"],
            ...
        }
    ],
    ...
})?;
```

将 `src/main.cv` 替换为下面的程序。

```carven run
private fn twice(n: i32) -> i32 => n * 2;

fn main() {
    println(twice(21));
}

test "twice doubles a positive number" {
    check(twice(21) == 42);
}
```

```sh
carven query --sources
carven build --release demo
carven run demo
carven test demo
```

第一条命令列出源码。第二条为这次构建选择 Release。第三条按工程默认配置运行并打印 `42`。最后一条执行该目标的内联测试。用 `carven test src/main.cv` 可以在解释器中运行文件的测试。

## 按文件职责组织工程

| 文件 | 加入方式 |
| --- | --- |
| `src/math.cv` | 把函数移到这个文件，去掉模块私有标记，在调用方写 `import math using twice;` |
| `tools/report/main.cv` | 为该实际路径增加一个目标。模块名是 `tools.report.main` |
| `crafts/meter/api.cv` | 通过 `meter::api` 导入公开声明 |
| C++ 实现文件 | 加入使用该文件的目标的源码列表，按需配置原生选项 |
| 独立测试驱动 | 在 `BuildPlan.tests` 中添加具名测试目标 |

导入关系决定所需的模块。模块名只省略工程根下第一层 `src/`。如果 `math.cv` 和 `src/math.cv` 是两个文件，它们会争用同一个模块名。需要收集一棵目录树里的独立入口时使用 `source_files`。单独存放只作为测试输入的夹具。

## 扩展构建计划

- 目标种类包括 `Executable`、`StaticLibrary` 和 `SourceLibrary`。按名称声明产品依赖。设置 `groups` 后可用 `carven build -g tools` 等命令构建整组。禁用自动构建的目标仍然可以显式请求或作为依赖构建。
- 在 `profiles.debug` 和 `profiles.release` 中设置不同配置的选项。工程默认采用 Debug。通用设置放在 `options.settings` 中，头文件目录、库、宏和额外编译输入放在 `options.native` 中。`cxx` 留空时选择配套的 xclang，填写驱动路径可选用自备工具链。
- 内联测试适合验证局部行为，可以访问同一模块内的私有声明。用独立的调用程序验证公开接口。具名测试目标可以向测试驱动传递参数和已构建的产品路径。用 `carven test -g NAME` 选择测试组。

如果某个平台需要自行实现 SDK 头文件中的接口，在 `SourceLibrary` 的 `headers` 里列出对应的头文件，再让使用它的产品依赖这个库。其他头文件仍使用 SDK 的默认实现。例如，浏览器 Playground 提供自己的输出流。单独设置 `cxx` 只会更换 C++ 编译器，默认实现保持不变。

## 脚本执行

要按 Release 配置构建，使用 `carven build --release`。如果执行 `carven interpret build.cv -- build --release`，`--` 后面的内容是[脚本参数](../language/entry-testing.md)。只有脚本主动读取这些参数并据此调整计划，构建配置才会改变。

工程命令告诉 `project` 要执行哪个动作。自定义脚本也可以使用 [`ResolvedProject`](../../standard/api/build.project.md) 解析一次计划，再请求构建宿主执行多个动作。

[示例计划](../../../examples/build.cv)演示了 C++ 混合目标，[编译器计划](../../../build.cv)演示了分组和独立测试。
