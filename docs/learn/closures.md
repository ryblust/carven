# Capture state and pass behavior

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/closures.md)

Keep a multiplier or a counter available between calls by capturing it in a closure. A closure is a function that can use values from the surrounding code.

## Capture a snapshot

```carven run
var factor = 2;
let scale = [factor](item: i32) => item * factor;
factor = 10;
println(scale(21), factor);
```

The capture list `[factor]` copies the current value, 2. Later, `factor` changes to 10, but `scale(21)` still multiplies by 2. That gives `42 10`. To share a counter across calls, capture it with `[&count]`.

```carven run
var count = 0;
let advance = [&count]() {
    count += 1;
    return count;
};

println(advance(), advance(), count);
```

The first call increments `count` to 1 and the second increments it to 2. Even a copy of `advance` updates the same counter. Keep `count` in scope as long as you use the closure.

## Pass behavior to a function

```carven run
fn apply(callback: fn(i32) -> i32, value: i32) -> i32 => callback(value);

let factor = 2;
let scale = [factor](item: i32) => item * factor;
println(apply(scale, 21), apply([](item) => item + 1, 21));
```

The callback takes an `i32` and returns an `i32`. The first call doubles 21. The second adds 1, so the program prints `42 22`. Its empty capture list `[]` means it uses no surrounding variables.

A returned closure can own its captured value. Here `copy` owns a copy and `view` borrows the original. Both calls produce 42.

```carven run
fn multiplier(factor: i32) => [factor](item: i32) => item * factor;

let scale = multiplier(2);
let copy = scale;
let view: fn(i32) -> i32 = scale;

println(copy(21), view(21));
```

## Keep only the readings you need

```carven run
fn select(values: [i32], accept: fn(i32) -> bool) -> Vector<i32> {
    var result: Vector<i32> = [];
    for value in values {
        if accept(value) => result.push(value);
    }
    return result;
}

let minimum = 20;
let enough = [minimum](value: i32) => value >= minimum;
let selected = select([18, 21, 32], enough);
println(selected.length(), selected[0]);
```

The function `select` borrows the callback while it filters the readings. The returned vector owns the results. With `minimum` set to 20, the vector contains 21 and 32. Raise the minimum to 30 and only 32 remains.

## Change the result type

```carven run
fn apply<T, U>(value: T, callback: fn(T) -> U) -> U => callback(value);

let suffix = "!";
let label = [suffix](value: i32) => f"item {value}{suffix}";
println(apply(42, label));
```

Here `T` is `i32` and `U` is `String`. Try changing the callback to return a number.

[All lessons](README.md) · Next [Test success and failure paths](testing.md)
