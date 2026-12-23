# Records and collections

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/aggregates.md)

Keep the price and quantity of an item together. Then choose a collection for a fixed set of counts or a growing list of sensor readings.

## Represent a line item

```carven run
struct Item {
    price: i32,
    quantity: i32,
}

fn total(item: Item) -> i32 => item.price * item.quantity;

let item = Item { quantity: 3, price: 12 };
println(total(item));
println(item);
```

A `struct` groups related values into named fields. You can supply the fields in either order. The program prints `36` followed by the name and value of each field in `item`.

Try `Item {}` to set both fields to zero, or `Item { price: 12, ... }` to use the default for `quantity`. Add another field to `Item`, give it a value and check the output.

Keep the original definitions of `Item` and `total`. Replace the rest of the file with the code below. Carven can tell that each pair of braces creates an `Item` from the return type of `sample`, the type of `empty` or the parameter of `total`. The program prints `0 36` and then `10`.

```carven
fn sample() -> Item => { price: 12, quantity: 3 };

let empty: Item = {};
println(total(empty), total(sample()));
println(total({ price: 5, quantity: 2 }));
```

## Sum the elements of an array

```carven run
let counts = [1, 2, 3];
var total = 0;

for count in counts {
    total += count;
}

println(total);
println(counts);
```

The array has three elements. The first is `counts[0]`. The loop adds all three to get 6.

## Represent alternatives

```carven run
enum Reply {
    Empty,
    Number(i32),
}

fn describe(reply: Reply) -> i32 => match reply {
    .Empty => 0,
    .Number(value) => value,
};

println(describe(Reply::Number(42)), describe(.Empty));
println(Reply::Number(42));
```

A `Reply` can be empty or carry a number. The `.Number(value)` pattern gives that number a name. Because `describe` expects a `Reply`, you can write `.Empty` for `Reply::Empty`.

Keep the enum and replace the rest of the program. This version returns −1 for a number less than or equal to zero.

```carven
fn describe(reply: Reply) -> i32 => match reply {
    .Empty => 0,
    .Number(value) if value > 0 => value,
    .Number(_) => -1,
};

println(describe(.Empty), describe(.Number(42)), describe(.Number(-3)));
```

A guard such as `if value > 0` can fail. The final arm covers the rest. Add `Pair(i32, i32)` to the enum and check which pattern is missing. Then return the sum of the pair.

Patterns also unpack records and arrays. This prints `7 0`.

```carven run
struct Batch {
    enabled: bool,
    counts: [i32; 2],
}

fn total(batch: Batch) -> i32 => match batch {
    { enabled: true, counts: [left, right] } => left + right,
    { enabled: false, ... } => 0,
};

println(total({ enabled: true, counts: [3, 4] }), total({ enabled: false, counts: [3, 4] }));
```

## Keep a variable number of readings

```carven run
var accepted: Vector<i32> = [];
for reading in [18, -3, 21] {
    if reading >= 0 => accepted.push(reading);
}

let first = accepted.remove(0);
println(first, accepted.length(), accepted[0]);
```

Each `push` adds one reading at the end. Calling `remove(0)` returns 18 and moves 21 to index 0. The program prints `18 1 21`, the removed value, the new length and the remaining reading.

To use the same record shape for different sensor types, introduce a type parameter `T`.

```carven run
struct Reading<T> {
    sensor: i32,
    value: T,
}

let count = Reading<i32> { sensor: 101, value: 21 };
let voltage = Reading<f64> { sensor: 102, value: 3.3 };
println(count.value, voltage.value);
```

[All lessons](README.md) · Next [Read, update, and transfer values](ownership.md)
