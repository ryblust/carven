# 生成和构建 C++

[文档](../README.md) · [本节目录](README.md) · [English](../../toolchain/artifacts.md)

用 `carven compile -o out/generated app.cv` 写出 C++ 和清单。省略 `-o` 时写到 `build/generated`。每个产品使用独立的输出目录。只想预览代码时用 `carven compile --stdout app.cv`。

## 选择入口

| 产品 | 命令 | 谁提供进程入口 |
| --- | --- | --- |
| 原生程序 | `carven compile app.cv` | 有显式入口或可执行顶层语句时由 Carven 提供 |
| C++ 宿主 | `carven compile --no-entry math.cv` | 宿主 |
| 测试程序 | `carven compile --tests math.cv` | 生成的测试运行器 |

只有声明的模块也可以单独转译。链接可执行文件时要提供一个进程入口。测试使用独立的可执行文件。转译完成后仍需编译和链接 C++。

## 读取清单

读取输出根目录中的 `manifest.json`。用 `roots` 和 `inputs` 跟踪源码依赖。`artifacts` 中的生成文件路径相对于输出根。保持 `include_dirs` 的搜索顺序。C++ 消费者使用 `carven/api/` 下的公开头文件。模块实现的路径由生成器管理。

[外部构建示例](../../../tests/integration/README.md)介绍了 CMake 和 xmake 使用的清单。`native_units` 记录依赖图。适配器通过 `native_sources` 取得需要编译的文件，通过 `system_libraries` 取得平台相关的库。选中的每个文件编译一次。应用自行提供的第三方实现需加入相应目标。如果转译标记为不可缓存，外部输入变化后重新配置工程。

## 原生设置

计算 `isize` 或 `usize` 的值时，宿主与目标需要使用一致的指针宽度。运行库要求 `f32` 和 `f64` 分别符合 IEEE 754 的 binary32 和 binary64。编译选项应保持浮点比较和求值顺序。在需要捕获 C++ 异常的编译单元中开启异常支持。

[SIMD 类型](../../../crafts/carven/runtime/simd/types.hpp)按目标选择 AArch64 NEON、在 x86 上启用的 AVX2 或可移植实现。共享这些类型和内联定义的编译单元应使用一致的目标选项。定义 `CARVEN_SIMD_FORCE_PORTABLE` 可以测试可移植路径。

## 外部构建

使用在 `share` 下安装了 CMake 包或 xmake 规则的 SDK。把环境变量 `CARVEN_PREFIX` 设为工具链根目录的绝对路径。下面两个工程都用一个内容为 `println(42);` 的 `app.cv`。选择 C++20 工具链，链接的各个单元使用一致的目标 ABI。

### CMake

将以下内容保存为 `CMakeLists.txt`。

```cmake
cmake_minimum_required(VERSION 3.21)
project(demo LANGUAGES CXX)
find_package(Carven CONFIG REQUIRED)
add_executable(app)
carven_target_sources(app app.cv)
```

```sh
cmake -S . -B out -DCarven_DIR="$CARVEN_PREFIX/share/cmake/Carven"
cmake --build out
```

已有的库目标用 `carven_target_sources(bridge NO_ENTRY bridge.cv)`，独立测试程序用 `carven_target_sources(suite TESTS checks/suite.cv)`。参见[三个目标的完整示例](../../../tests/integration/cmake/CMakeLists.txt)。

### xmake

保存为 `xmake.lua`，再执行 `xmake build app` 和 `xmake run app`。

```lua
includes(path.join(os.getenv("CARVEN_PREFIX"), "share", "xmake", "carven"))
set_languages("c++20")
target("app")
    set_kind("binary")
    add_rules("carven")
    add_files("app.cv")
```

C++ 提供 main 时写 `add_rules("carven", {entry = false})`。独立测试程序写 `add_rules("carven", {tests = true})`。参见[混合工程](../../../tests/integration/xmake/xmake.lua)。

Carven 发现导入的模块并提供生成文件和依赖信息。外部构建系统选择目标和编译参数，负责增量构建及链接。自行编写的 C++ 实现和第三方库由使用它们的目标声明。
