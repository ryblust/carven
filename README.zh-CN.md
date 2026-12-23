# Carven

[English](README.md) · [入门教程](docs/zh/learn/README.md) · [文档](docs/zh/README.md) · [示例](docs/zh/guides/examples.md) · [路线图](docs/zh/development/roadmap.md)

Carven 可以用来写脚本、原生程序和与 C++ 互操作的库。写代码时可以直接解释执行，需要原生程序时，再把同一份源码编译成 C++。Carven 的编译器和构建脚本也都用 Carven 编写。

Carven 的两条设计原则直接体现在日常代码里。

**读到调用处，就能看出函数可以怎样使用你的数据。** 传入 `text`，函数可以读取它。传入 `&text`，函数可以修改它。传入 `&&text`，函数会接管它的所有权。三种写法中，变量的类型始终是 `String`。在 `read_text(path)?` 中，末尾的 `?` 表示把读取失败继续向外传递。

**元编程依然是编程。** 同一个函数既可以在编译期处理字符串，也可以在运行时处理用户输入。编写库时，还可以用熟悉的循环和条件判断遍历一个类型的字段，决定如何编码每个字段。更多讨论见[设计原则](docs/zh/development/principles.md)。

## 安装

下载适合你的平台的 [Carven 0.2.0 工具链](https://github.com/ryblust/carven/releases)，完整解压到空目录，把其中的 `bin` 目录加入 `PATH`。运行 `carven --version`，确认输出为 `carven 0.2.0`。

[安装与 VS Code 配置](docs/zh/toolchain/install.md)列出了各平台的要求。要从源码构建编译器，请阅读[自举指南](docs/zh/development/README.md)。

## 运行第一个程序

把下面的程序保存到空目录中，文件名为 `hello.cv`。

```carven run
import std::ascii using is_digit;

const fn digits(text: str) -> String {
    var result = String {};
    for ch in text.chars {
        if is_digit(ch) => result.push(ch);
    }
    return result;
}

const code = digits("B4-2");
println(code);
```

在文件所在目录分别运行这两条命令。第一条解释执行，第二条构建并运行原生程序，两次都会打印 `42`。

```sh
carven interpret hello.cv
carven run hello.cv
```

循环依次取出 `B4-2` 中的 ASCII 数字。`const fn` 允许在编译期调用这个函数，`const code` 则要求在编译期算出结果。把它改成 `let code`，同一个循环就可以在运行时执行。

接下来可以从[第一个程序](docs/zh/learn/first-program.md)开始学习，也可以试试[在编译期给字符分类](docs/zh/learn/tokens.md)。

## 创建工程

```sh
carven init hello
cd hello
carven run
```

新工程会打印 `Hello, Carven!`。把 `src/main.cv` 的内容替换成上面 `hello.cv` 的代码，再执行一次 `carven run`，就会打印 `42`。[构建脚本](docs/zh/toolchain/projects.md)指定入口文件，编译器沿着导入关系找到其他模块。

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
