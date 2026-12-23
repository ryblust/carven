# 原生契约与失败

[文档](../README.md) · [本节目录](README.md) · [English](../../interop/contracts.md)

Carven 调用已有的 C++ 函数时，用 `= ::命名空间::函数名` 指定要调用的函数。要为 Carven 声明编写新的 C++ 实现，可以省略这个绑定，再按生成的签名在 C++ 源文件中定义 `invoke`。

## 编写原生实现

在 `platform/storage.cv` 中声明失败类型和操作。

```carven
struct ReadError { code: i32 }
private import(cpp) fn read(path: str) -> String throw ReadError;
```

下面的最小实现拒绝空路径，其他情况返回空字符串。将实现文件加入使用它的目标。

```cpp
#include <carven/providers/platform/storage.hpp>
#include <string_view>

namespace carven::providers::platform::storage::read {
auto invoke(std::string_view path) noexcept -> Completion {
    if (path.empty()) return Completion::failure(ReadError{42});
    return Completion::success_from([] { return Result{}; });
}
}
```

生成的头文件定义了 `Result` 和 `Completion`。调用 `success_from` 可以直接在存放返回值的位置构造字符串。

契约还规定了如何使用每个实参。Read 允许在调用期间读取，Write 允许修改调用方传入的值，Take 表示转移所有权。如果输入失效后仍需使用结果，返回值就应当拥有自己的数据。

## 在 C++ 中处理失败

[流收集器](../../../examples/stream_collector/workflow.cv)可以修改传入的两个流，返回的报告拥有自己的数据。它声明的失败类型为 `RecordTooLong`。在文件开头包含 `<carven/api/stream_collector/workflow.hpp>` 和 `<iostream>`，在接收两个流的函数中分别处理各种结果。

```cpp
namespace workflow = carven::api::stream_collector::workflow;
const auto result = workflow::collect(first, second);
if (result.is_stopped()) return 1;
if (const auto* error = result.failure_if<workflow::RecordTooLong>()) {
    std::cerr << error->bytes << " bytes exceed " << error->limit << '\n';
    return 1;
}
if (const auto* ok = result.success_if()) {
    std::cout << ok->value.total << '\n';
    return 0;
}
return 1;
```

使用定义模块提供的类型名。失败列表中增加其他类型后，原来的名字仍然是 `workflow::RecordTooLong`。使用指向完成对象内部的指针时，保持该对象存活。参见[完整 C++ 调用方](../../../examples/stream_collector/main.cpp)。

## 处理 C++ 异常

生成的原生入口和导入桥具有 `noexcept` 边界。可恢复的异常需要在离开这个边界前由适配器捕获。例如，把可能抛出异常的读取操作放在 C++ 的 `try` 块中，捕获具体的 I/O 异常并返回 `Completion::failure(ReadError{42})`。适配器需要异常支持时，在目标设置中启用 `.Exceptions(true)`。异常逃出 `noexcept` 函数会终止进程。Carven 调用方可以用 `?` 传播返回的失败，也可以用 `try` 和 `catch` 恢复。

原生资源使用 RAII 管理。无法移动的原生对象应直接在最终位置构造，也可以通过拥有对象的句柄提供接口。C++ 指针有效期、同步和 ABI 要求由适配器负责。
