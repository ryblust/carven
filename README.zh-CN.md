# Carven

[English](README.md) · [入门教程](docs/zh/learn/README.md) · [文档](docs/zh/README.md) · [示例](docs/zh/guides/examples.md) · [路线图](docs/zh/development/roadmap.md)

Carven 是一门面向原生开发的高级语言。你可以先把程序当脚本运行，再把同一份源码编译成 C++，沿用已有的库和工具。也可以把 Carven 运行时嵌入 C++ 应用，在程序运行时替换一段逻辑，保留应用的状态。

写第一个脚本的人和写标准库的人，应该能用上同一套工具。哪些函数可以修改玩家的分数？看调用处就知道。想让打印函数自动跟上玩家信息的变化？写一个循环，让编译器为每个字段生成代码。

## 给玩家加分

给 Ada 加两分，然后打印她的每项信息。把下面的代码保存到空目录中的 `score.cv`。

```carven run
import std::meta using { meta, field }

struct Player {
    name: String,
    score: i32,
}

fn award(&player: Player, points: i32) {
    player.score += points;
}

fn show<T>(value: T) {
    const for member in meta<T>().fields {
        println(f"{member.name}: {field(value, member)}");
    }
}

var player = Player { name: "Ada", score: 40 };
award(&player, 2);
show(player);
```

[安装 Carven](#安装) 后，在这个目录里先解释执行，再构建并运行原生程序。

```sh
carven interpret score.cv
carven run score.cv
```

两次都会打印相同的结果。

```text
name: Ada
score: 42
```

`award(&player, 2)` 允许函数修改玩家的分数。`show(player)` 只能读取玩家的信息。两处传入的都是同一个 `Player`。

`show` 在编译期用 `const for` 遍历字段声明，在运行时用 `field` 读取每个字段的当前值。试着在 `Player` 中加上 `level: i32,`，再在创建玩家时填入 `level: 3`。重新运行，`show` 就会多打印一行 `level: 3`。

用 `carven compile score.cv --stdout` 查看生成的 C++。搜索 `(value).score`，就能找到循环展开后读取分数的那一行。

[热更新示例](docs/zh/interop/hosting.md)把计分规则交给 Carven，游戏进度留在 C++ 里。游戏运行时，把规则从 `points + 10` 换成 `points * 2`。同样输入 100，更新前提交的调用得到 110，更新后提交的调用得到 200。

第一次接触编程，可以先从[第一个程序](docs/zh/learn/first-program.md)开始。想继续用字段信息生成代码，可以看看[静态反射](docs/zh/language/reflection.md)和[配置解析示例](examples/config_inspector/options.cv)。

Carven 的编译器和构建脚本也用 Carven 编写。[设计原则](docs/zh/development/principles.md)介绍了如何在代码中表达所有权转移、处理失败和判断抽象的成本。

## 安装

下载适合你的平台的 [Carven 0.2.0 工具链](https://github.com/ryblust/carven/releases)，完整解压到空目录，把其中的 `bin` 目录加入 `PATH`。运行 `carven --version`，确认输出为 `carven 0.2.0`。

[安装与 VS Code 配置](docs/zh/toolchain/install.md)列出了各平台的要求。要从源码构建编译器，请阅读[自举指南](docs/zh/development/README.md)。

## 创建工程

```sh
carven init hello
cd hello
carven run
```

新工程会打印 `Hello, Carven!`。把 `src/main.cv` 的内容替换成上面 `score.cv` 的代码，再执行一次 `carven run`，就会打印玩家信息。[构建脚本](docs/zh/toolchain/projects.md)指定入口文件，编译器沿着导入关系找到其他模块。

| 想做什么 | 从这里开始 |
| --- | --- |
| 跟着小程序边写边学 | [入门教程](docs/zh/learn/README.md) |
| 读取、修改或转移一个值 | [语言参考](docs/zh/language/README.md) |
| 处理文本、集合和文件 | [标准库](docs/zh/standard/README.md) · [核心 API](docs/standard/api/core.md) |
| 检查、测试或分析工程 | [命令行](docs/zh/toolchain/cli.md) |
| 调用 C++、嵌入 Carven 或热更新逻辑 | [互操作](docs/zh/interop/README.md) · [宿主与热更新](docs/zh/interop/hosting.md) |
| 接入 CMake 或 Xmake | [外部构建示例](tests/integration/README.md) |
| 参与开发 | [编译器](docs/zh/compiler/README.md) · [开发指南](docs/zh/development/README.md) · [网站](website/README.md) |

Carven 使用 [MIT 许可证](LICENSE)。
