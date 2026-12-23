# Calculations with functions

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/functions.md)

Use one function to calculate the cost of three items and another to subtract a discount.

```carven run
fn line_total(price: i32, quantity: i32) -> i32 => price * quantity;

fn discount(total: i32) => total - 3;

println(discount(line_total(12, 3)));
```

Carven first calls `line_total(12, 3)` to get 36. It then calls `discount(36)` and prints `33`.

Use `fn` to declare a function. Give each parameter a name and a type. In `line_total`, `-> i32` specifies the return type. In `discount`, Carven infers the return type from the expression after `=>`.

## Decide the delivery charge

```carven run
fn delivery(total: i32) -> i32 {
    if total >= 100 => return 0;

    return 8;
}

println(delivery(36));
```

For an order of 36, the function returns 8. At 100 or more, `return 0` ends the call immediately. You can express the same rule with `if`. The next program prints `8 0`.

```carven run
fn delivery(total: i32) -> i32 => if total >= 100 { 0 } else { 8 };

println(delivery(36), delivery(120));
```

A function can also print a result directly.

```carven run
fn show_total(total: i32) => println("Total:", total);

show_total(36);
```

## Return related values

```carven run
fn delivery(total: i32) -> i32 => if total >= 100 { 0 } else { 8 };
fn amount((price, quantity): (i32, i32)) -> i32 => price * quantity;
fn price_and_delivery(total: i32) -> (i32, i32) => (total, delivery(total));

let (items, shipping) = price_and_delivery(amount((12, 3)));
println(items, shipping, items + shipping);
```

The parameter of `amount` gives the two items in a tuple the names `price` and `quantity`. The function `price_and_delivery` returns another tuple. The caller takes it apart to print the subtotal, the delivery charge and their sum, `36 8 44`.

## Read program arguments

To read arguments from the command line, give `main` a parameter named `args`. Save the program as `main.cv` and run it from a terminal.

```carven run
fn main(args) {
    println("Arguments:", args.length());
    for argument in args {
        println("Argument:", argument);
    }
}
```

```sh
carven interpret main.cv -- Ada Lin
```

The program receives `Ada` and `Lin` as two arguments after `--`. Run it again with `-- "Ada Lin"`. The shell now passes a single argument that contains a space.

[All lessons](README.md) · Next [Records and collections](aggregates.md)
