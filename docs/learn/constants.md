# Compile-time preparation

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/constants.md)

Build a list of enabled routes before the program starts. Then change a copy of a configuration at runtime and inspect the fields of a record.

## Prepare route names once

```carven run
import std::utf using starts_with;

struct Route {
    path: String,
    enabled: bool,
}

const fn enabled_paths(routes: [Route]) -> Vector<String> {
    var result: Vector<String> = [];
    for route in routes {
        if route.enabled && starts_with(route.path, "/") => result.push(route.path);
    }
    return result;
}

const routes: Vector<Route> = [
    { path: "/health", enabled: true },
    { path: "/users", enabled: true },
    { path: "/debug", enabled: false },
    { path: "missing-slash", enabled: true },
];
const paths = enabled_paths(routes);

const test "enabled absolute paths" {
    check(paths.length() == 2);
    check(paths[0] == "/health");
    check(paths[1] == "/users");
}

for path in paths {
    println(path);
}
```

Declaring `enabled_paths` with `const fn` lets you call it at compile time or at runtime. Here `const paths` tells the compiler to compute this particular list at compile time.

Run `carven test main.cv` to check the two paths in `const test`. Run `carven interpret main.cv` to print `/health` and `/users`.

## Edit a runtime copy

```carven run
import std::json using JSONValue;

const defaults = JSONValue::parse(r#"{"retries":3,"enabled":true}"#)?;

const test "configuration" {
    let retries = try {
        defaults.get("retries")?.as_i64()?
    } catch {
        _ => fail("configuration must contain integer retries"),
    };
    check(retries == 3);
}

var active = defaults;
let compact = active.to_json()?;
active.set("retries", &&JSONValue::integer(5))?;
println(compact);
println(active.to_json()?);
```

The compiler parses the JSON once to produce `defaults`. At runtime the program copies it to `active` and prints the copy before and after changing the retry count from 3 to 5. The original stays unchanged.

If a constant initializer fails, compilation stops. The next example handles a parsing failure by choosing port 8080.

```carven run
import std::core using NumberParseError;

const fn configured_port(text: str) -> u16 => try {
    u16::parse(text)?
} catch {
    NumberParseError(_) => 8080,
};

const port = configured_port("invalid");

const test "fallback port" {
    check(port == 8080);
}

println(port);
```

Replace `"invalid"` with `"443"` and run `carven test main.cv`. The static test now fails. Change the expected port to 443 and run the test again.

## Compare checking and running a program

```carven run
const "prepare data" {
    var labels: Vector<String> = ["health", "users"];
    labels.push("metrics");
    println("Preparing", labels.length(), "routes");
}

println("Running");
```

Run `carven check main.cv`. You’ll see `Preparing 3 routes`. Run `carven interpret main.cv` and you’ll also see `Running`.

Inside a `const` block, ordinary variables and loops already run at compile time. Use `let` or `var` for local calculations. A local `const` asks the compiler to prepare its value before ordinary control flow runs. To print only when a condition holds, call `println` directly in the branch.

## Specialize a function

```carven run
fn weighted(value: i32, const (count, weight): (i32, i32)) -> i32 {
    const { println("Preparing weights", count, weight); }

    var total = value;
    const for index in 0..count {
        total += weight + index;
    }
    return total;
}

println(weighted(10, (3, 2)), weighted(20, (3, 2)));
```

The two calls share the same static pair. Preparation prints once. `const for` expands the body for indices 0, 1, 2. The runtime results are 19 and 29.

`const if` selects the division only for a nonzero divisor. Independent errors such as a misspelled name can still be reported in an unselected branch.

```carven run
fn scale(value: i32, const divisor: i32) -> i32 {
    const if divisor == 0 {
        return 0;
    } else {
        const factor = 100 / divisor;
        return value * factor;
    }
}

println(scale(2, 0), scale(2, 4));
```

`const match` selects an arm from a static pattern. The selected expression can still use a runtime argument.

```carven run
fn adjust(value: i32, const policy: (bool, i32)) -> i32 => const match policy {
    (true, offset) => value + offset,
    (false, _) => value,
};

println(adjust(7, (true, 5)), adjust(7, (false, 5)));
```

## Inspect fields by declaration

```carven run
import std::meta using { field, meta }

struct Reading {
    count: i32,
    active: bool,
}

let sample = Reading { count: 7, active: true };
const for member in meta<Reading>().fields {
    println(member.name, field(sample, member));
}
let values = const for member in meta<Reading>().fields => field(sample, member);
println(values);
```

The first loop prints `count 7` and `active true` in declaration order. The second collects the field values into a tuple of type `(i32, bool)`. Change `active: bool` to `active: i32` and `true` to `1`, then compare the results.

[All lessons](README.md) · Next [Classify characters at compile time](tokens.md)
