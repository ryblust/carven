# Choose when work runs

Compare the total price of a new batch with a baseline calculated before the program starts. Both calculations use the same function.

```carven run
const fn total(prices: [i32]) -> i32 {
    var sum = 0;
    for price in prices {
        sum += price;
    }
    return sum;
}

const baseline = total([10, 15, 17]);
let current = total([10, 16, 18]);
println(current - baseline);
```

The first batch costs 42 and the second costs 44, so the program prints `2`. Declaring `total` with `const fn` allows the compiler to evaluate it. Declaring `baseline` with `const` requires the compiler to do so for the first batch. Change the second list and run the program again.

A constant list of prices and a list read from a live connection can share this algorithm. The host determines which operations are available during evaluation. See [compile-time preparation](../learn/constants.md) and [execution](../compiler/execution.md).
