# Split a program into modules

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/modules.md)

Move a calculation into a separate file so other parts of the program can call it. Then package a pricing rule for use in another project.

## Call a function in another file

Create a directory with two files. Put this declaration in `math.cv`.

```carven
fn add(left: i32, right: i32) -> i32 => left + right;
```

Save the caller as `main.cv` in the same directory. Put imports at the start of the file. Here `using add` brings the name `add` into scope.

```carven
import math using add;

println(add(20, 22));
```

```sh
carven check main.cv
carven interpret main.cv
```

The program prints `42`. Pass only `main.cv` to the command. The compiler follows the import to find `math.cv`.

`import math` starts at the module root. `import .math` starts in the current module’s directory. Both find the same file here. If you move both files into a subdirectory, use `import .math using add;` to keep looking next to the caller.

Append a second function to `math.cv`.

```carven
fn subtract(left: i32, right: i32) -> i32 => left - right;
```

Now import both functions in `main.cv`. Close the group with `}` and omit the semicolon. Run `carven interpret main.cv` again. You should see `42 16`.

```carven
import math using { add, subtract }

println(add(20, 22), subtract(20, 4));
```

## Share a module through a Craft

A Craft groups modules under one name for other code to import. In a separate empty directory, create `crafts/pricing/quote.cv`. The Craft is `pricing` and the module is `quote`.

```carven
private fn delivery(quantity: i32) -> i32 => if quantity >= 10 { 0 } else { 8 };

export fn total(price: i32, quantity: i32) -> i32 => price * quantity + delivery(quantity);
```

Create `main.cv` alongside the `crafts` directory. Run `carven interpret main.cv` from the directory that contains `main.cv`.

```carven
import pricing::quote using total;

println(total(12, 3));
```

The client pays 36 for the items and 8 for delivery, so the total is `44`. The `private` function `delivery` is available only in `quote.cv`. With no visibility marker, a function is visible within the Craft. The `export` on `total` lets the client import it from `pricing::quote`.

Remove `export` from `total`, run `carven check main.cv`, then restore it. Importing a function in another module does not publish it from that module.

## Choose local names

```carven run
import std::core using String as Text;
import std::io using println as write_line;

let names: Vector<Text> = ["north", "south", "west"];
write_line(names.length(), names[1]);
```

The aliases `Text` and `write_line` stand for `String` and `println` in this file. Both original names are available by default. Other names, such as `NumberParseError` in the [next lesson](failures.md), need an explicit import.

[All lessons](README.md) · Next [Handling failures](failures.md)
