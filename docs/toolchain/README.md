# Using the toolchain

[Documentation](../README.md) · [中文](../zh/toolchain/README.md)

[Install and configure VS Code](install.md) · [Command reference](cli.md) · [Projects and tests](projects.md) · [C++ output](artifacts.md)

Choose a command by the result you need.

| Goal | Start with |
| --- | --- |
| Try a short program without a native build | `carven interpret hello.cv` |
| Check a file and its imports | `carven check hello.cv` |
| Run a standalone native program | `carven run hello.cv` |
| Work with several targets | Run `carven init demo`, enter `demo`, then run `carven query` and `carven build` |
| Find a declaration or explain a call | [Search, inspect and preview a rename](inspect.md) |
| Understand an error or apply a suggestion | [Diagnostics and formatting](diagnostics.md) |
| Build generated files in an existing C++ project | [CMake and xmake](artifacts.md#external-builds) |

Run project commands in the directory containing `build.cv`. Use
`carven help` to list commands and `carven help run` for one command.
