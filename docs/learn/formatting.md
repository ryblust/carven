# Format and print results

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/formatting.md)

Print an order number with leading zeros and an amount with two decimal places. Keep status messages separate so another program can read the results.

## Send results and messages to different streams

```carven run
println("quantity", 3, true);
println();
eprintln("status", "ready");
```

`println` separates arguments with spaces and ends the line. With no arguments it prints a blank line. `eprintln` sends status information to standard error.

## Format an order

```carven run
let id = 42;
let amount = 12.5;
let message = f"Order {id:04}: {amount:.2f}";
println(message);
```

Start the string with `f` and put each expression inside braces. The result is a `String`. Here `:04` pads the order number with zeros and `:.2f` prints the amount to two decimal places. The output is `Order 0042: 12.50`. Double a brace to print it literally.

## Append one item at a time

```carven run
var report: String = {};

for index in 0..3 {
    report.append_format(f"[{index}]");
}

println(report);
```

This prints `[0][1][2]`. Use `append_format` with an `f` literal and `append` with existing text. Interpolated expressions run once from left to right. Read the current length into a local before appending it. If you also want to append the existing contents, take a copy first.

[All lessons](README.md) · Next [Split a program into modules](modules.md)
