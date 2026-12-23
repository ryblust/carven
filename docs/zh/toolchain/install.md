# 安装 Carven

[文档](../README.md) · [本节目录](README.md) · [English](../../toolchain/install.md)

在[发行页面](https://github.com/ryblust/carven/releases)选择与操作系统、处理器和 C 运行库匹配的压缩包。核对公布的校验值后，解压到空目录，保留执行权限和符号链接。包含 `bin`、`crafts`、`lib` 和 `xclang` 的目录就是工具链根目录。

在 macOS 或 Linux 上，假设工具链位于 `$HOME/tools/carven`，运行以下命令。

```sh
export PATH="$HOME/tools/carven/bin:$PATH"
carven --version
carven help
```

在 Windows PowerShell 中，假设工具链位于 `$HOME\tools\carven`，运行以下命令。

```powershell
$env:Path = "$HOME\tools\carven\bin;$env:Path"
carven --version
carven help
```

这些设置只影响当前终端。要长期使用，请将同一路径写入 shell 配置或用户环境变量。移动工具链时一并移动整个目录。从源码安装请参考[构建 Carven](../development/README.md)。

## 验证两种执行方式

在空的工作目录中执行以下命令。

```sh
carven init hello
cd hello
carven interpret src/main.cv
carven run
```

两次运行都应打印 `Hello, Carven!`。最后一步用随附的 C++ 工具链构建原生程序。在 macOS 上，请安装 Command Line Tools 或 Xcode 来提供系统 SDK。如果解释执行成功而原生构建失败，先从诊断中核对 C++ 编译器、SDK 和链接器。

## VS Code

安装 Carven 扩展。已有本地安装包时，运行 **Extensions: Install from VSIX…** 并选择该文件。打开工程文件夹，确认内容可信后信任工作区，打开 `src/main.cv`。远程工作区需要在远端安装工具链。

在表达式中输入 `"abc".` 查看文本操作。把指针悬停在名称上查看类型和说明，通过“转到定义”打开源码声明。[分词教程](../learn/tokens.md)演示了静态求值。

| 设置或命令 | 适用场景 |
| --- | --- |
| `carven.serverPath` | VS Code 找不到语言服务器时，填写 `carven-lsp` 的完整路径 |
| `carven.target` | 多目标工程中指定分析目标，留空采用默认选择 |
| **Carven: Reload Project** | 修改 `build.cv` 后刷新工程计划 |
| **Carven: Restart Language Server** | 更新工具链后重启语言服务器 |

排查编辑器与终端的差异时，先确认两者使用同一份 SDK。保存当前编辑，再用终端检查磁盘上的文件。
