# 与 C++ 相互调用

[文档](../README.md) · [English](../../interop/README.md)

可以从 Carven 调用 C++ 库，也可以在已有的 C++ 应用中调用 Carven 函数。下面两个例子都需要在本机进行原生构建。要在应用运行期间加载或替换 Carven 代码，请看[宿主与热更新](hosting.md)。

## 从 Carven 调用 C++

保存为 `absolute.cv`，运行 `carven run absolute.cv`，结果为 `42`。

```carven
import <cstdlib>;

private import(cpp) fn absolute(n: i32) -> i32 = ::std::abs;

println(absolute(-42));
```

头文件提供 C++ 声明。Carven 声明指定调用时使用的名称、参数访问方式和返回类型。前导 `::` 表示从 C++ 全局命名空间开始查找。重载选择和转换由原生编译器检查。解释器执行这个调用需要宿主已登记相应实现。

## 从 C++ 调用 Carven

在空目录中创建三个文件。先编写 `math.cv`。`export(cpp)` 让 C++ 可以调用 `twice`，`private` 则把 Carven 中的调用范围限制在当前模块。

```carven
private export(cpp) fn twice(n: i32) -> i32 => n * 2;
```

在 `main.cpp` 中包含生成的头文件。头文件路径和命名空间都由 Carven 模块的路径决定。

```cpp
#include <carven/api/math.hpp>
#include <iostream>

int main() {
    std::cout << carven::api::math::twice(21) << '\n';
}
```

在 `build.cv` 里列出这两个源文件。

```carven
import std::build using project;

project({
    targets: [{ name: "host", sources: ["math.cv", "main.cpp"], ... }],
    ...
})?;
```

在这个目录运行 `carven run host`，C++ 的 `main` 函数会打印 `42`。如果你用其他构建系统生成可执行文件，请看 [C++ 产物](../toolchain/artifacts.md)。

## 决定哪些代码可以调用函数

| 声明 | Carven 中的可见范围 | 实现方 |
| --- | --- | --- |
| `private import(cpp) fn` | 声明所在模块 | C++ |
| `import(cpp) fn` | 同一工程或 Craft 内的模块 | C++ |
| `export import(cpp) fn` | 其他 Craft 也可使用 | C++ |
| `private export(cpp) fn` | 声明所在模块 | Carven，提供公开 C++ 入口 |
| `export(cpp) fn` | 同一工程或 Craft 内的模块 | Carven，提供公开 C++ 入口 |
| `export fn` | 其他 Craft 也可使用 | Carven |

原生导入会在当前模块声明一个函数。普通模块导入让当前模块能直接使用已有的名字。Carven 代码可以直接调用可见的函数。

如果导出给 C++ 的函数接收私有记录，生成的头文件可能会公开记录的布局。如果要把布局留在库内，可以改用句柄。

## 使用原生类型

- 双引号中的头文件路径相对于声明所在文件。尖括号中的路径按 C++ 头文件搜索顺序解析。用 `import <vector> using std::vector;` 引入名称，或直接写 `::std::vector<i32>`。本地重名可以用别名区分。头文件或宏冲突时，把适配代码放入不同的 C++ 文件。
- 原生值使用 C++ 提供的构造函数。`(&values).push_back(4)` 允许这次调用修改可写的原生接收者。使用视图或指针期间应保持所有者存活。修改所有者前确认原生库的失效规则。
- `c"text"` 提供指向静态存储中只读字节的指针，末尾有零字节。`str` 单独记录长度。向 C 接口传递文本时，注意内部零字节和临时存储的生命周期。
- 顶层 `#[cpp]` 块把 C++ 放进所属模块。定义应只在一个编译单元中出现。参见[完整片段](../../../tests/fixtures/modules/bridge.cv)。较大的适配代码可以使用独立的 C++ 文件。

关于原生实现入口、所有权和异常恢复，参见[原生契约与失败](contracts.md)。
