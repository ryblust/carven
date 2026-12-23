# Branches and loops

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/control.md)

Use the stock count to decide which label to display. Then use a loop to add several counts together.

## Select a value

```carven run
let quantity = 3;
let label = if quantity > 0 { "in stock" } else { "empty" };
println(label);
```

The comparison `quantity > 0` produces a `bool`. Only one branch runs. Its final expression becomes the value of `label`. Change `quantity` to 0 and the output changes from `in stock` to `empty`.

Use `=>` when a branch contains a single statement. Here the function returns 0 immediately if the count is negative. The [next lesson](functions.md) explains how to write a function.

```carven run
fn clamp_count(value: i32) -> i32 {
    if value < 0 => return 0;
    return value;
}

println(clamp_count(-3), clamp_count(12));
```

The declaration inside the braces uses the outer `price` to compute a new, local `price`. The program prints `15` inside the block and `12` after it.

```carven run
let price = 12;

if price < 20 {
    let price = price + 3;
    println(price);
}

println(price);
```

## Count with ranges

```carven run
var total = 0;

for value in 1..5 {
    total += value;
}

println(total);
```

Both loops add the numbers 1 through 4 and give 10. The range `1..5` excludes 5, while `1..=4` includes 4. Changing `end` after creating `values` leaves the saved range unchanged.

```carven run
var end = 4;
let values: Range<i32> = 1..=end;
end = 8;

var total = 0;
for value in values {
    total += value;
}
println(values, total);
```

Here `code.byte_length()` returns a `usize`, so the loop index also has type `usize`. Its values run from 0 through 3.

```carven run
let code = "A-17";
let positions = 0..code.byte_length();
println(positions);

for index in positions {
    println(index);
}
```

## Classify a score

```carven run
let score = 85;
let label = match score {
    ..0 => "invalid",
    0..60 => "retry",
    60..=100 => "pass",
    101.. => "invalid",
};
println(label);
```

`match` checks arms in order. Try 59, 60, 100, and 101. The first and last arms cover scores outside 0 through 100.

## Stop or skip an iteration

```carven run
var index = 0;

while index < 3 {
    println(index);
    ++index;
}

for var i = 0; i < 3; ++i {
    if i == 1 => continue;
    println(i);
}
```

The first loop prints 0, 1, 2. The second skips 1 with `continue` and still runs `++i`. Use `break` to leave a loop as soon as the answer is known.

```carven run
var candidate = 1;

while {
    if candidate * candidate >= 20 => break;
    ++candidate;
}

println(candidate);
```

## Avoid a division by zero

```carven run
let count = 0;
let enough = count != 0 && 100 / count >= 10;
let empty_or_enough = count == 0 || 100 / count >= 10;

println(enough, empty_or_enough);
```

The program prints `false true` even though `count` is 0. With `&&`, a false left operand decides the result. With `||`, a true left operand does the same. Both expressions skip the division.

[All lessons](README.md) · Next [Calculations with functions](functions.md)
