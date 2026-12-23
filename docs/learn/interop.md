# Call C++ and export an interface

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/interop.md)

Call a C++ function from Carven, then expose a Carven function to C++ callers. Run the native examples on your computer with the [installed toolchain](../toolchain/install.md).

## Call a native function

Save each of the next two programs as `main.cv` and use `carven run main.cv`. The C++ compiler reads the declarations from the headers. The interpreter can execute a native call only if the host has registered an implementation.

```carven
import <cstdio> using std::printf;

let greeting = c"Hello from C++";
printf(c"%s\n", greeting);
println(greeting);
```

A `c` literal supplies a NUL-terminated C string. The first call uses C++ and the second uses Carven. Both print the same greeting.

```carven
import <vector> using std::vector;

var values = vector { 1, 2, 3 };
(&values).push_back(4);
let count: usize = values.size();
println(count, values[3]);
```

Here `vector` names the C++ container. The `&` in `(&values).push_back(4)` allows the method to modify it. The program prints `4 4` because the container now has four elements and the last element is 4. Check the bounds of a native container before indexing it.

The next example uses the Carven JSON library. You can run it with `carven interpret main.cv`. It adds a default port only if the configuration omits `port`.

```carven run
import std::json using { JSONValue, JSONParseError, JSONValueError }

fn configure(text: str) -> String throw JSONParseError + JSONValueError {
    var config = JSONValue::parse(text)?;
    if !config.has("port")? => config.set("port", JSONValue::integer(8080))?;
    return config.to_json()?;
}

println(configure(r#"{"enabled":true}"#)?);
```

## Declare a native contract

Save this as `main.cv` and run `carven run main.cv`. The result is 42.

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

The `#[cpp]` block defines `native_double` in C++. The `private import(cpp)` declaration lets this Carven module call it. The `export(cpp)` declaration lets C++ call the wrapper `doubled`. Add `private` before `export(cpp)` to restrict Carven callers to this module while keeping the C++ entry public.

## Export a checked update

Save this as `labels.cv`. Validate both outcomes before using the header in C++.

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

Find `rename` in `generated/carven/api/labels.hpp`. The caller supplies writable text and can inspect the outcome. Follow the [interop guide](../interop/README.md) to link the generated units to a C++ client.

## Recover from a C++ exception

Create a new directory. Save this file as `build.cv` to enable C++ exceptions for the target.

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

Create `port.cv` beside it. The adapter catches the two conversion exceptions and returns the declared `InvalidPort` failure. The empty record argument lets the C++ template infer its type.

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

The first call prints `Port: 8080`. The remaining calls reject a word, an out-of-range number, and a numeric prefix with trailing text. Carven handles the typed result. Any C++ exception that escapes the adapter’s `noexcept` boundary terminates the program.

[All lessons](README.md) · Next [Use native pointers](pointers.md)
