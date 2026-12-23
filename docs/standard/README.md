# Standard library

Choose a task below. Each guide explains how to call the operations and what they cost. Follow a module name for the public declarations. English and Chinese readers share the same signature tables.

| Task | Modules |
| --- | --- |
| [Parse a number, inspect a type, test a result](values.md) | [core](api/core.md), [meta](api/meta.md), [testing](api/testing.md) |
| [Work with text and UTF-8](text.md) | [ascii](api/ascii.md), [utf](api/utf.md) |
| [Store, search, sort, and process items](collections.md) | [collections](api/collections.md), [order](api/order.md), [parallel](api/parallel.md), [simd](api/simd.md) |
| [Read and write structured data](data.md) | [json](api/json.md), [toml](api/toml.md) |
| [Read a file, write output, run a command](io.md) | [io](api/io.md), [fs](api/fs.md), [process](api/process.md) |
| [Coordinate work and exchange bytes](async.md) | [async](api/async.md), [time](api/time.md), [channel](api/channel.md), [net](api/net.md) |
| [Build and analyze a project](tools.md) | [build](api/build.md), [compiler](api/compiler.md), [analysis](api/analysis.md) |

## Use a declaration

A module path selects the source of a name. Import only the names you need to spell. For example, this program uses `Lookup` through its result without naming the type.

```carven run
import std::utf using find;

match find("apple", "p") {
    .Found(index) => println(index),
    .Missing => println("missing"),
}
```

This prints `1`. To declare the result explicitly, add `import std::collections using Lookup;` and bind `let result: Lookup<usize> = find("apple", "p");`.

The core types, `assert`, `addressof` and the four print functions are available by default. The [test operations](../language/entry-testing.md) `check`, `require` and `fail` also need no import, but require an active test. Import other names such as `swap`, `meta`, `Operation`, and SIMD types when you use them. Write `Type::factory(...)` for an associated function and `value.method(...)` for a method.

## Read the signatures

Each module page groups signatures by declaration. Indented rows list fields, enum cases, and methods. Follow the source link for function bodies. Built-in operations use the call forms in the guides.

- `self` reads the receiver. `&self` needs a writable receiver. `&&self` consumes it. For ordinary arguments use `&name` for Write and `&&name` to transfer a named value.
- `[T]` borrows elements. `Vector<T>` owns them. Keep the owner alive and finish using views before a change can invalidate them.
- `throw` lists recoverable failures. Propagate with `?` or handle the failure. Check preconditions such as a nonempty vector before calling `pop`.
- `const fn` can participate in static evaluation. The current host must also provide the required operations and grant access to any external inputs.

[Learn](../learn/README.md) · [Language](../language/README.md) · [Toolchain](../toolchain/README.md) · [C++ interop](../interop/README.md) · [中文](../zh/standard/README.md)
