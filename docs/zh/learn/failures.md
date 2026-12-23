# 失败处理与恢复

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/failures.md)

订单数量无效时，把出错的值告诉调用方。调用方可以选用备用值，也可以把失败继续传给上层。

## 拒绝无效数量

```carven run
struct InvalidQuantity {
    value: i32,
}

fn line_total(price: i32, quantity: i32) -> i32 throw InvalidQuantity {
    if quantity <= 0 => throw InvalidQuantity { value: quantity };

    return price * quantity;
}

let total = try {
    line_total(12, 0)?
} catch {
    InvalidQuantity(error) => {
        println("Invalid quantity:", error.value);
        0
    },
};

println("Total:", total);
```

数量为正时，`line_total` 返回一个 `i32`。否则，它用 `throw` 抛出 `InvalidQuantity`，其中保留了输入的数量。调用后的 `?` 把失败传给外层 `try`。`catch` 分支打印无效数量，再用 0 作为总价。把数量改成 3，结果就是 36。

保留 `InvalidQuantity` 和 `line_total`，把函数后面的内容替换成下面两行。第一行打印 `Total: 36`。第二行没有处理失败，程序会报告错误并以非零状态退出。

```carven
println("Total:", line_total(12, 3)?);
println("Total:", line_total(12, 0)?);
```

## 就地恢复或继续传递

```carven run
struct MissingPrice {}
struct Offline {}

fn price(has_price: bool) -> i32 throw MissingPrice {
    if !has_price => throw MissingPrice {};
    return 15;
}

fn fee(online: bool) -> i32 throw Offline {
    if !online => throw Offline {};
    return 2;
}

private fn quote(has_price: bool, online: bool) -> i32 => (price(has_price) + fee(online))?;

fn total(has_price: bool, online: bool) -> i32 throw Offline => try {
    quote(has_price, online)?
} catch {
    MissingPrice(_) => 12,
    _ => rethrow,
};

fn main() {
    let price = try {
        total(false, true)?
    } catch {
        Offline(_) => 0,
    };

    println(price);
}
```

编译器能推导出，私有函数 `quote` 可能抛出 `MissingPrice` 或 `Offline`。遇到 `MissingPrice` 时，`total` 返回 12。遇到 `Offline` 时，它用 `rethrow` 继续向上传递，所以只需声明 `Offline`。试试 `total(true, false)`，看看 `main` 怎样处理这种情况。

共享函数和显式定义的 `main` 都要声明可能向外传递的失败，即使 `main` 标有 `private` 也一样。调用方要考虑声明中的每一种失败，哪怕当前输入都能成功。

## 先解析，再检查业务规则

```carven run
import std::core using NumberParseError;

struct InvalidPort {
    value: u16,
}

const fn port(text: str) -> u16 throw NumberParseError + InvalidPort {
    let value = u16::parse(text)?;
    if value == 0 => throw InvalidPort { value };
    return value;
}

fn display(text: str) => try {
    println("Port:", port(text)?);
} catch {
    NumberParseError(_) => println("Not a complete u16 number"),
    InvalidPort(error) => println("Reserved port:", error.value),
};

display("443");
display("65536");
display("0");
```

`443` 能通过两项检查。`65536` 超出 `u16` 的范围，解析就会失败。`0` 能解析成 `u16`，但不符合端口规则。可以直接调用 `u16::parse`。如果在签名或处理分支中写出 `NumberParseError`，就需要先导入它。

[全部课程](README.md) · 下一课 [捕获状态与传递行为](closures.md)
