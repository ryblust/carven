# 调用 C++ 与导出接口

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/interop.md)

先从 Carven 调用 C++ 函数，再把一个 Carven 函数导出给 C++ 使用。涉及原生代码的示例需要在本机[安装工具链](../toolchain/install.md)后运行。

## 调用原生函数

把下面两个程序分别保存为 `main.cv`，用 `carven run main.cv` 运行。C++ 编译器会读取头文件中的声明。要在解释器中调用原生函数，宿主必须先登记相应的实现。

```carven
import <cstdio> using std::printf;

let greeting = c"Hello from C++";
printf(c"%s\n", greeting);
println(greeting);
```

`c` 字面量提供以空字符结尾的 C 字符串。第一次通过 C++ 打印，第二次通过 Carven 打印，得到相同的问候语。

```carven
import <vector> using std::vector;

var values = vector { 1, 2, 3 };
(&values).push_back(4);
let count: usize = values.size();
println(count, values[3]);
```

这里的 `vector` 是 C++ 容器。`(&values).push_back(4)` 中的 `&` 允许这个方法修改容器。添加元素后，容器的长度是 4，最后一个元素也是 4，所以输出 `4 4`。访问原生容器的元素前要先确认下标在有效范围内。

下一个例子使用 Carven 标准库处理 JSON，可以直接用 `carven interpret main.cv` 运行。只有配置中缺少 `port` 字段时，程序才会补上默认端口。

```carven run
import std::json using { JSONValue, JSONParseError, JSONValueError }

fn configure(text: str) -> String throw JSONParseError + JSONValueError {
    var config = JSONValue::parse(text)?;
    if !config.has("port")? => config.set("port", JSONValue::integer(8080))?;
    return config.to_json()?;
}

println(configure(r#"{"enabled":true}"#)?);
```

## 声明原生契约

保存为 `main.cv` 并执行 `carven run main.cv`。结果为 42。

```carven
import <cstdint>;

#[cpp] ---
std::int32_t native_double(std::int32_t value) {
    return value * 2;
}
---

private import(cpp) fn native_double(value: i32) -> i32 = ::native_double;

export(cpp) fn doubled(value: i32) -> i32 => native_double(value);

println(doubled(21));
```

`#[cpp]` 块用 C++ 定义了 `native_double`。通过 `private import(cpp)`，当前 Carven 模块可以调用它。`export(cpp)` 让 C++ 可以调用包装函数 `doubled`。在 `export(cpp)` 前加上 `private`，能在 Carven 中调用 `doubled` 的就只有当前模块了。C++ 入口仍然公开。

## 导出带校验的更新操作

保存为 `labels.cv`。在 C++ 使用头文件之前，先验证成功和失败两种结果。

```carven
struct EmptyLabel {}

export(cpp) fn rename(&label: String, next: String) throw EmptyLabel {
    if next.is_empty() => throw EmptyLabel {};
    label = next;
}

test "rename a label" {
    var label: String = "before";

    try {
        rename(&label, "after")?;
    } catch {
        EmptyLabel(_) => fail("nonempty label was rejected"),
    }

    check(label == "after");
}

test "reject an empty label" {
    var label: String = "before";

    let rejected = try {
        rename(&label, "")?;
        false
    } catch {
        EmptyLabel(_) => true,
    };

    check(rejected);
    check(label == "before");
}
```

```sh
carven test labels.cv
carven compile -o generated labels.cv
```

在 `generated/carven/api/labels.hpp` 中找到 `rename`。调用方提供可写的文本，并能检查结果。按[互操作指南](../interop/README.md)把生成的编译单元链接到 C++ 客户端。

## 从 C++ 异常恢复

新建一个目录，把以下内容保存为 `build.cv`，为这个构建目标启用 C++ 异常。

```carven
import std::build using project;

project({
    targets: [{
        name: "port",
        sources: ["port.cv"],
        options: { settings: [.Exceptions(true)], ... },
        ...
    }],
    ...
})?;
```

在旁边创建 `port.cv`。适配器捕获两种转换异常并返回声明的 `InvalidPort` 失败。空记录参数让 C++ 模板推导其类型。

```carven
import <cstdint>;
import <stdexcept>;
import <string>;
import <string_view>;

struct InvalidPort {}

#[cpp] ---
#include <carven/runtime/value/outcome.hpp>

template<typename Failure>
auto parse_port_native(std::string_view text, const Failure& invalid) noexcept
    -> carven::runtime::Outcome<std::int32_t, Failure> {
    using Result = carven::runtime::Outcome<std::int32_t, Failure>;

    try {
        std::size_t used = 0;
        const int port = std::stoi(std::string{text}, &used);
        if (used != text.size() || port < 1 || port > 65535) {
            return Result::failure(invalid);
        }

        return Result::success_from([port]() noexcept -> std::int32_t { return port; });
    } catch (const std::invalid_argument&) {
        return Result::failure(invalid);
    } catch (const std::out_of_range&) {
        return Result::failure(invalid);
    }
}
---

private import(cpp) fn parse_port_native(text: str, invalid: InvalidPort) -> i32 throw InvalidPort = ::parse_port_native;

fn port(text: str) -> i32 throw InvalidPort => parse_port_native(text, {})?;

fn report(text: str) {
    try {
        println("Port:", port(text)?);
    } catch {
        InvalidPort(_) => println("Invalid port:", text),
    }
}

report("8080");
report("http");
report("99999999999999999999");
report("80suffix");
```

```sh
carven run
```

第一次调用输出 `Port: 8080`。其余调用分别拒绝单词、超出范围的数字和带有尾随文本的数字。Carven 处理返回的类型化结果。若仍有 C++ 异常越过适配器的 `noexcept` 边界，程序就会终止。

[全部课程](README.md) · 下一课 [使用原生指针](pointers.md)
