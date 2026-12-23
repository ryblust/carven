# 构建 Carven

[文档](../README.md) · [English](../../development/README.md)

[设计原则](principles.md) · [工程规范](conventions.md) · [测试](testing.md) · [路线图](roadmap.md)

准备一套能够编译当前源码的[完整工具链](../toolchain/install.md)。在仓库根目录执行命令。下列示例使用 POSIX shell，Windows 下请使用对应的 `.exe` 路径。

## 日常开发

```sh
carven build --release carven
carven run --release carven -- check src/carven.cv
carven test --release compiler-checks
```

第一条构建编译器，第二条用刚构建的编译器检查它自己的入口文件，第三条运行编译器检查套件。用 `carven build --release -g distribution` 同时构建格式化器、分析器、语言服务器和 Hosting 库。目标名称和分组见[根构建计划](../../../build.cv)。

## 自举与安装

要一起验证仓库里的编译器、标准库和运行库，选一个空的安装目录，按下面的顺序运行。

```sh
carven interpret scripts/toolchain/bootstrap.cv
build/release/bin/carven interpret tests/run.cv
build/release/bin/carven interpret scripts/toolchain/install.cv -- "$HOME/tools/carven"
"$HOME/tools/carven/bin/carven" --version
```

已安装的编译器解释执行 [bootstrap.cv](../../../scripts/toolchain/bootstrap.cv)，在独立工作区构建第一阶段编译器。第一阶段编译器再用当前源码构建发行组。测试驱动使用新构建的编译器。测试通过后，用同一个编译器执行安装脚本。

自举使用配套的 xclang。也可向自举脚本传入 `-- --xclang-archive PATH.tar.xz` 指定压缩包。构建机需要提供系统 SDK。[xclang 配置](../../../scripts/toolchain/xclang.cv)会核对宿主平台和归档摘要。

- 指定安装目录后，将其中的 `bin` 加入搜索路径。macOS 和 Linux 上可以用 `--bin-dir DIR` 在单独的目录创建命令链接。
- 不指定目录时，macOS 和 Linux 使用 `$XDG_DATA_HOME/carven` 或 `~/.local/share/carven`，在 `~/.local/bin` 创建链接。Windows 使用 `%LOCALAPPDATA%\Carven`。
- 要打包完整工具链，用尚未占用的输出路径运行 `build/release/bin/carven interpret scripts/toolchain/install.cv -- --archive carven.tar.gz`。分发时附上对应的校验文件。

## 在 CI 上自举

[CI](../../../.github/workflows/ci.yml) 下载各平台最新正式版的 Carven 工具链，用其中的编译器执行与本地相同的 `scripts/toolchain/bootstrap.cv`。每次 CI 只选一次 xclang 的最新稳定版，再按平台校验下载包。如果本地源码记录的 xclang 版本不同，复现 CI 构建时将 `CARVEN_XCLANG_SHA256` 设为已核实的对应平台归档摘要。

如果工具链随附的 xclang 与 CI 选定版本的摘要一致，直接复用。否则，自举脚本会验证并安装选定的 xclang。发行包缺失或校验失败会中止构建。在没有兼容编译器的平台上，可以从下文的 C++ 源码包开始自举。

发布时，在通过 CI 的同一提交上运行 [Distribution](../../../.github/workflows/distribution.yml)。它只收集构建产物。解压后核对各平台的工具链、源码包及对应的校验文件，再将这些文件和 VS Code 扩展分别上传到 GitHub Release。保留原文件名，下一次 CI 会按名称查找平台包。发布后，在 `main` 上运行 [Publish website](../../../.github/workflows/pages.yml)，并确认三个平台的下一轮自举都能从发行包启动。

## 从 C++ 源码开始

在已有可用工具链的 macOS 机器上，确保仓库的 `build/seed` 路径尚未占用，运行 `carven interpret scripts/toolchain/seed.cv`。完整复制生成的目录。源码种子包含生成的源码、响应文件和配套 Craft，可用来构建初始编译器。

以 macOS 为例，将 `XCLANG` 指向解压后的 xclang 目录，在种子目录下执行以下命令。

```sh
shasum -a 256 -c SHA256SUMS
export SDKROOT="$(xcrun --show-sdk-path)"
mkdir -p bin
"$XCLANG/bin/clang++" @build.rsp -o bin/carven
bin/carven --version
```

在 Linux 上用 `sha256sum -c SHA256SUMS` 和本机的 xclang 驱动。使用 GNU 目标时，核对所选 sysroot 和原生库使用的 glibc ABI。初始编译器需要能在目标机器上运行。用 `clang++ -dumpmachine` 检查目标。

在 Windows x86-64 上使用 xclang 的 MinGW 驱动。在 Git Bash 中设置 `XCLANG`，从种子目录执行以下命令。初始解释器在原生栈上递归处理表达式，链接时为这个程序预留 32 MiB 栈空间。

```sh
sha256sum -c SHA256SUMS
mkdir -p bin
"$XCLANG/bin/clang++.exe" @build.rsp -Wl,--stack,33554432 -o bin/carven.exe
bin/carven.exe --version
```

将 `bin/carven` 与同级的 `crafts` 放在一起。回到配套的源码仓库，用初始编译器的绝对路径和宿主平台的 xclang 归档执行自举。完成安装后，把[示例工程](../../../examples/README.md)复制到仓库外构建验证。

## 生成参考文档

使用与源码配套的 SDK，在仓库根目录运行 `carven interpret scripts/docs/reference.cv`。脚本一次调用 `Project.standard` 就能取得 `carven doc` 使用的声明签名、说明和诊断规则，并据此生成 GitHub 模块页和中英文网站共用的索引。运行 `carven interpret scripts/docs/reference.cv -- --check` 检查内容是否过期，检查模式不写文件。

[网站构建](../../../website/README.md)直接读取本目录下的文档和英文原文。修改教程顺序时同步更新两种语言的教程目录。

## 仓库脚本

[构建计划](../../../build.cv)放在仓库根目录。在根目录运行 [`scripts/`](../../../scripts/) 下的维护脚本。格式化器、分析器、语言服务器和 Hosting 库的源码放在 [`tools/`](../../../tools/) 下。

[标准库分析接口](../../../crafts/carven/std/analysis.cv)供[审查脚本](../../../scripts/review/)调用，[分析器](../../../tools/analyzer/)负责工程查询。在仓库根目录运行 `carven interpret scripts/review/impact.cv -- examples`。修改并保存一个示例文件，然后按回车，查看这次改动会影响哪些模块。

[工具链脚本](../../../scripts/toolchain/)负责自举、安装和导出源码种子。复制、归档和校验用到的系统工具由[平台模块](../../../scripts/toolchain/platform.cv)选择。
