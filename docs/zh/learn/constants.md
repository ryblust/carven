# 编译期准备

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/constants.md)

先在程序启动前筛选出已启用的路由，再试试如何在运行时修改配置副本，以及如何逐个查看结构体的字段。

## 提前准备路由名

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

用 `const fn` 声明的 `enabled_paths` 既能在编译期调用，也能在运行时调用。这里用 `const paths` 明确要求编译器提前算出这份列表。

运行 `carven test main.cv`，让 `const test` 验证两条路径。运行 `carven interpret main.cv`，程序会打印 `/health` 和 `/users`。

## 修改运行时副本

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

编译器提前解析 JSON，得到 `defaults`。程序运行时把它复制给 `active`，然后把副本中的重试次数从 3 改为 5。比较修改前后的两行输出，原始配置始终不变。

常量初始化失败会中止编译。如果有合适的备用值，可以在初始化时处理失败。下面的例子在解析失败时选用端口 8080。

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

把 `"invalid"` 改成 `"443"`，运行 `carven test main.cv`。这时静态测试会失败。把预期端口改为 443，再运行一次测试。

## 比较检查代码和运行程序时的输出

```carven run
const "prepare data" {
    var labels: Vector<String> = ["health", "users"];
    labels.push("metrics");
    println("Preparing", labels.length(), "routes");
}

println("Running");
```

运行 `carven check main.cv`，会看到 `Preparing 3 routes`。再运行 `carven interpret main.cv`，还会看到 `Running`。

在 `const` 块内，普通的变量和循环已经在编译期执行，局部计算用 `let` 或 `var` 即可。局部 `const` 要求在普通控制流执行之前准备好它的值。如果只想在某个条件成立时打印，就把 `println` 直接写在那个分支里。

## 按静态输入生成函数实例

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

两次调用使用同一对静态输入，准备消息只打印一次。`const for` 按下标 0、1、2 展开正文，运行时得到 19 和 29。

`const if` 只在除数非零时选择除法。未选中的分支仍会检查能独立判断的错误，例如拼错的名字。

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

`const match` 根据静态输入匹配模式。选中的表达式仍可以使用运行时参数。

```carven run
fn adjust(value: i32, const policy: (bool, i32)) -> i32 => const match policy {
    (true, offset) => value + offset,
    (false, _) => value,
};

println(adjust(7, (true, 5)), adjust(7, (false, 5)));
```

## 按声明查看字段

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

第一个循环按声明顺序打印 `count 7` 和 `active true`。第二个循环把两个字段的值组成类型为 `(i32, bool)` 的元组。把 `active: bool` 改为 `active: i32`，再把 `true` 改成 `1`，比较两次输出。

[全部课程](README.md) · 下一课 [在编译期给字符分类](tokens.md)
