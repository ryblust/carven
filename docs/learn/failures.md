# Handling failures

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/failures.md)

Reject an order with an invalid quantity and tell the caller which value caused the problem. The caller can choose a fallback or pass the failure on.

## Reject an invalid quantity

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

When `quantity` is positive, `line_total` returns an `i32`. Otherwise it uses `throw` to report an `InvalidQuantity` that carries the input. The `?` on the call sends this failure to the enclosing `try`. Its `catch` block prints the quantity and uses 0 as the total. Change the quantity to 3 to get 36.

Keep `InvalidQuantity` and `line_total`. Replace everything after the function with these two lines. The first prints `Total: 36`. The second passes the failure out of the program, which reports the error and exits with a nonzero status.

```carven
println("Total:", line_total(12, 3)?);
println("Total:", line_total(12, 0)?);
```

## Recover locally or pass a failure on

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

The compiler infers that the private helper `quote` can report `MissingPrice` or `Offline`. The function `total` handles `MissingPrice` by returning 12. It uses `rethrow` to pass `Offline` to its caller, so it declares only `Offline`. Try `total(true, false)` and see how `main` handles it.

Shared functions and an explicit `main` must declare the failures they pass to the caller. This also applies to `main` when it is declared `private`. The caller must account for every declared failure even if all current inputs succeed.

## Parse first, then check policy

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

The parser accepts `443`. It rejects `65536` because that number exceeds the range of `u16`. It accepts `0`, but the port rule rejects it. You can call `u16::parse` directly. Import `NumberParseError` when you name it in a signature or handler.

[All lessons](README.md) · Next [Capture state and pass behavior](closures.md)
