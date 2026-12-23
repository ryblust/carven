# Native contracts and failures

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/interop/contracts.md)

Choose how a Carven function connects to its C++ implementation. To call an existing function, bind its name with `= ::namespace::function`. To implement a new function, omit the binding and define `invoke` in a C++ source file using the generated signature.

## Implement a provider

In `platform/storage.cv`, declare a failure and the operation.

```carven
struct ReadError { code: i32 }
private import(cpp) fn read(path: str) -> String throw ReadError;
```

Here is a minimal provider that rejects an empty path and returns an empty
string otherwise. Include its implementation in the consuming target.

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

The generated header defines `Result` and `Completion`. The call to `success_from` constructs the string directly in the storage for the result.

The contract also specifies how the implementation can use each argument. Read permits inspection during the call. Write allows changes to the caller’s value. Take transfers ownership. If the result must outlive the input, return a value that owns its data.

## Handle a failure in C++

The [stream collector](../../examples/stream_collector/workflow.cv) accepts
two streams by Write and returns an owning report. It declares
`RecordTooLong` as a failure. In a function with two input streams,
include `<carven/api/stream_collector/workflow.hpp>` and `<iostream>`
at file scope and handle each outcome.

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

Use the type declared by the defining module. Adding another failure to
the list leaves the spelling of `workflow::RecordTooLong` intact. Keep the
completion object alive while using any pointer into it. See the
[complete C++ caller](../../examples/stream_collector/main.cpp).

## Recover from a C++ exception

Generated native entry points and import bridges use `noexcept`. Catch
recoverable exceptions inside the adapter before they leave this boundary.
For example, surround a throwing read with a C++ `try` block, catch the
specific I/O exception and return `Completion::failure(ReadError{42})`.
Enable exceptions for the adapter with `.Exceptions(true)` in the target
settings if required. An exception escaping a `noexcept` function terminates
the process. A Carven caller can propagate the returned failure with `?`
or handle it with `try` and `catch`.

Use RAII to release native resources. When the native object cannot move,
construct it in its final location or expose an owning handle. Keep C++
pointer validity, synchronization and ABI requirements in the adapter.
