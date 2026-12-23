# Call across the C++ boundary

[Documentation](../README.md) · [中文](../zh/interop/README.md)

Call a C++ library from Carven or use a Carven function in an existing C++ application. Both examples use a local native build. To load or replace Carven code while the application runs, see [Hosting](hosting.md).

## Call C++ from Carven

Save this file as `absolute.cv` and run `carven run absolute.cv`. It prints `42`.

```carven
import <cstdlib>;

private import(cpp) fn absolute(n: i32) -> i32 = ::std::abs;

println(absolute(-42));
```

The header supplies the C++ declaration. The Carven declaration gives the
call its local name, parameter access and return type. The leading `::` starts
lookup in the global C++ namespace. Native compilation checks overload
selection and conversions. Execution in the interpreter requires a registered
host implementation.

## Call Carven from C++

Create three files in an empty directory. Start with `math.cv`. The `export(cpp)` declaration makes `twice` callable from C++. The `private` marker limits Carven callers to this module.

```carven
private export(cpp) fn twice(n: i32) -> i32 => n * 2;
```

In `main.cpp`, include the generated header. Carven derives both the header path and the namespace from the module path.

```cpp
#include <carven/api/math.hpp>
#include <iostream>

int main() {
    std::cout << carven::api::math::twice(21) << '\n';
}
```

List both source files in `build.cv`.

```carven
import std::build using project;

project({
    targets: [{ name: "host", sources: ["math.cv", "main.cpp"], ... }],
    ...
})?;
```

Run `carven run host` in that directory. The C++ function `main` prints `42`. If you use another build system to produce the executable, see [C++ output](../toolchain/artifacts.md).

## Choose who can call a function

| Declaration | Who can name it in Carven | Implementation |
| --- | --- | --- |
| `private import(cpp) fn` | Declaring module | C++ |
| `import(cpp) fn` | Modules in the same project or Craft | C++ |
| `export import(cpp) fn` | Other Crafts too | C++ |
| `private export(cpp) fn` | Declaring module | Carven, with a public C++ entry |
| `export(cpp) fn` | Modules in the same project or Craft | Carven, with a public C++ entry |
| `export fn` | Other Crafts too | Carven |

A native import declares a function in the current module. A regular module import makes an existing name available locally. Within Carven, call the visible function directly.

If a C++ entry takes a private record, the generated header may expose the record’s layout. Use a handle to keep the layout inside the library.

## Work with native types

- A quoted header path is relative to the declaring file. Angle brackets
  use the C++ include search path. Select names with
  `import <vector> using std::vector;` or write `::std::vector<i32>`.
  An alias disambiguates local names. Isolate conflicting headers or macros in
  separate C++ adapters.
- Construct native values with the constructors supplied by C++. A call
  such as `(&values).push_back(4)` grants write access to a mutable native
  receiver. Keep the owner alive while using a view or pointer. Check the
  library's invalidation rules when the owner changes.
- `c"text"` supplies a pointer to immutable, null-terminated bytes with
  static storage. A `str` records its length. When passing text to a C API,
  account for embedded zero bytes and the lifetime of any temporary storage.
- A top-level `#[cpp]` block places C++ in the owning module. Keep definitions
  in one translation unit. See a [complete fragment](../../tests/fixtures/modules/bridge.cv).
  For larger adaptations, give the C++ implementation its own file.

See [native contracts and failures](contracts.md) for provider definitions,
ownership and exception recovery.
