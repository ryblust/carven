# 模块与可见性

[文档](../README.md) · [本节目录](README.md) · [English](../../language/modules.md)

## 三种导入路径

把导入语句写在文件开头。例如，写上 `import std::json using JSONValue;` 后，当前模块就能直接使用 `JSONValue`。其他模块要用这个名字，仍需自行导入。导入不会运行目标模块的程序入口。分析时，编译器仍会执行必要的编译期代码。

在[工程](../toolchain/projects.md)中，`src/model/item.cv` 定义模块 `model.item`。用 `import model.item using Item;` 导入其中的 `Item`。只有工程根目录下的第一层 `src/` 会省略，例如 `tools/gen/src/item.cv` 对应 `tools.gen.src.item`。

一个 Craft 包含 `crafts/<name>/` 下的模块。每个 Craft 各有自己的模块域，普通工程模块共享另一个域。以 `crafts/foo/models/user.cv` 为例，不同导入路径的查找起点如下。

| 导入路径 | 查找起点 | 选中的文件 |
| --- | --- | --- |
| `std.utf` | 当前模块域的根目录 | `crafts/foo/std/utf.cv` |
| `.std.utf` | 当前模块所在的目录 | `crafts/foo/models/std/utf.cv` |
| `json::parser` | 指定的 Craft | `crafts/json/parser.cv` |
| `std::utf` | `carven` Craft 的标准库 | `crafts/carven/std/utf.cv` |

前两种写法都在当前模块域内查找。后两行都使用限定路径，其中 `std::utf` 是 `carven::std.utf` 的简写。导入目标必须存在，模块不能导入自身。

每个源文件对应一个规范模块路径。各部分必须匹配 `[A-Za-z_][A-Za-z0-9_]*`，可以使用关键字。路径以 `crafts` 开头时，后面必须同时有 Craft 名和模块路径。其他位置的 `crafts` 没有特殊含义。编译器检查所有显式指定的根文件，再沿导入关系递归检查依赖。其余候选文件不参与分析。

导入单个名字或使用 `using *` 时，末尾写 `;`。使用 `using { Point, length }` 这样的列表时，右花括号后不写分号。[C++ 头文件导入](../interop/README.md)也遵循这一标点规则，提供的原生声明独立于 Carven 模块。用 `carven lint` 可以检查未使用的导入。

## 标准模块与默认名字

部分标准声明由编译器内置，无需对应的源文件。内置声明和同一模块中的源码声明遵循相同的名字查找和可见性规则，声明冲突会报错。

| 模块 | 默认可见 | 需要显式导入的例子 |
| --- | --- | --- |
| `std::core` | 标量类型、`str`、`String`、`Vector`、`Range`、`addressof`、`assert` | `swap`、`NumberParseError` |
| `std::io` | `print`、`println`、`eprint`、`eprintln` | `stdin` |
| `std::testing` | 测试中的 `check`、`require`、`fail` | |
| `std::meta` | | `meta`、`field`、`active_case`、`construct`、`supports` |
| `std::simd` | | 向量与掩码类型 |
| `std::async` | | `Operation`、`when_all`、`yield_once` |

导入函数只绑定选中的声明。用 `u16::parse(text)?` 传播解析失败时可以省去类型名。在捕获或签名中写出 `NumberParseError` 时还需 `import std::core using NumberParseError;`。同一模块可以同时提供源码声明和内置声明，两者使用相同的名字查找规则。

## 库源文件组织

库的入口模块导出公开声明。例如 `std/utf.cv` 导出 UTF 接口，从 `std/utf/scan.cv` 等模块导入辅助函数。目录只用来组织文件。要使用 `std::simd.scan` 这样的公开子模块，需要按它自己的路径导入。

## 导入别名

```carven
import std::core using String as Text;
import std::async using { Operation, when_all as join }
```

`as` 前的名字必须对导入方可见，后面的别名是这一项唯一引入的本地名。两者都必须是普通标识符。别名保留原声明的身份、类型、访问方式和失败契约。默认名字仍然有效，例如导入 `print as write` 后仍可用 `print`。

单名导入和列表中的每个名字都可以有别名，通配导入不能有别名。可以用不同名字导入同一声明。重复的本地名会报错，与导入顺序无关。

## 声明与名字查找

函数、结构体、类、枚举和模块常量共享同一个命名空间，不支持重载。声明名必须是普通标识符，不能是关键字。`ptr` 还额外保留，不能用作模块声明名、类型参数名或导入的本地名。内置类型名可以被遮蔽。模块路径、限定名和成员名的组成部分可以使用关键字，Carven 模块的 `using` 选择仍要求普通标识符。没有转义标识符的写法。

编译器先识别类型和函数声明，再按依赖关系检查签名、常量和静态求值所需的函数体。因此常量可以前向引用，函数可以相互递归。常量求值不能有循环依赖。

查找表达式中的名字时，编译器依次考虑词法绑定、模块声明和 Carven 导入、显式导入的原生名字、默认标准名字，以及打开的 C++ 命名空间。

- 模块声明和显式 Carven 导入都优先于通配导入，两者同名则冲突。
- 多个通配导入提供同一个名字时，只有实际使用该名字才会报歧义，即使它们指向同一声明。
- 显式导入的原生名字可以遮蔽默认名字，但不能与 Carven 绑定同名。如果找到的声明种类不符，编译器会报错，不会继续尝试默认声明。

在类型位置，编译器优先查找类型参数，忽略运行时局部变量和函数参数。在表达式的限定名中，词法绑定和类型参数优先。例如 `fn f(String: i32) -> String` 的结果仍为默认的 `String`，参数名却会挡住表达式中的 `String::from_str`。这时可以像上例一样导入 `String as Text`，再用 `Text::from_str`。同名声明不改变字面量后缀、推断类型或结构化类型语法的含义。

同一词法作用域不能重复声明名字。内层声明可以遮蔽外层绑定。lambda 使用外层运行时绑定时仍须显式捕获。

## 可见性

函数、结构体、类、枚举和模块常量的可见范围取决于声明所在的模块，与导入路径的写法无关。

| 声明 | 可见范围 |
| --- | --- |
| `private` | 定义模块 |
| 无修饰符 | 同一 Craft 内的模块，或同属普通工程的模块 |
| `export` | 同一次编译中的所有模块，包括其他 Craft |

普通工程跨文件共享声明时省略修饰符即可。通过宿主 API 选择入口也无需 `export`。在表达式里，`::` 用来选择类型的关联操作、枚举成员或原生限定名。调用已导入的函数时使用本地名，例如上例中的 `join(...)`。

公开接口不能暴露调用方不可见的类型。编译器递归检查参数、结果、失败集合、可调用类型、字段、枚举载荷和底层类型、数组，以及常量的类型和最终值。只在函数体或常量计算过程中用到的内部类型不受此限制。类的私有字段可以使用模块私有类型，类操作仍遵循各自的可见性规则。

## 原生函数

`import(cpp)` 指定原生实现。加 `private` 限制为本模块调用，加 `export` 允许其他 Craft 调用。`export(cpp)` 提供 C++ 入口，保留普通 Craft 可见性。`private export(cpp)` 将 Carven 名字限制在模块内，同时保留 C++ 接口。生成的公开 C++ 签名若涉及私有表示，其变化仍影响原生调用者。跨 Craft 的 Carven 接口和 C++ 入口各用一条声明，两者可以调用同一份实现。见 [C++ 互操作](../interop/README.md)。
