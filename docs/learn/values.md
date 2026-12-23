# Name and update values

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/values.md)

Add one item to an order and recalculate the subtotal. The quantity changes, but the unit price stays the same.

```carven run
let unit_price = 12;
var quantity = 2;
quantity += 1;
const tax_percent: i32 = 5;
let subtotal = unit_price * quantity;
println(subtotal, tax_percent);
```

The output is `36 5`. The first number is the subtotal, and the second is the tax rate as a percentage.

- `let` keeps the unit price fixed.
- `var` lets you update the quantity. The statement `quantity += 1;` adds one.
- `const` sets the tax rate at compile time.

Change `var` to `let` and run `carven check main.cv`. Which line tries to change the quantity?

## Choose a type

Without a type annotation, an integer literal normally has type `i32` and a decimal literal has type `f64`. To specify a type, write it after the name. Here `count` has type `u8`, which holds integers from 0 to 255. Use `as` to convert an existing value to another type.

```carven run
let count: u8 = 12;
let total = count as i32;
let fraction: f32 = 1.5;
println(count, total, fraction);
```

Why does `1 / 2` sometimes give zero? Compare `half` and `ratio`. Integer division discards the fractional part. The `f64` annotation on `ratio` makes both literals floating-point numbers, even inside parentheses.

```carven run
let half = 1 / 2;
let ratio: f64 = (1 / 2);
println(half, ratio, 1.2 * 2, 2 * 1.2);
```

The program prints `0 0.5 2.4 2.4`. In the two products, the decimal literal can appear on either side.

Now add `let one = 1;` and `println(one / 2, (one as f64) / 2);`. The variable `one` already has type `i32`. Convert it **before** dividing to get `0.5`. Converting `half` would give `0.0`.

## Check the range before converting

```carven run
let small: u8 = 250;
let wrapped = small + 10;
const folded: u8 = 250 + 10;
println(wrapped, folded);
```

Both additions produce `4`. The sum, 260, exceeds the largest `u8` value, so it wraps around to 4. Check that the result will fit before adding or converting to a smaller type. A literal such as `300` cannot initialize a `u8` directly. Integer division by zero stops execution.

## Name two values together

```carven run
var (unit_price, quantity) = (1200, 3);
quantity += 1;
println(unit_price * quantity);
```

The pair `(1200, 3)` is a tuple. The declaration gives each value a name, and `var` makes both variables mutable. Use `_` for an item you don’t need. Carven still evaluates its initializer.

[All lessons](README.md) · Next [Branches and loops](control.md)
