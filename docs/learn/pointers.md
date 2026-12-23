# Use native pointers

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/pointers.md)

Update a stock count through a pointer. Then call the same function with a null pointer to see why the check matters.

## Take the address of storage

```carven run
fn restock(target: ptr<&i32>, amount: i32) {
    if target != nullptr => *target += amount;
}

fn level(source: ptr<i32>) -> i32 {
    if source == nullptr => return 0;
    return *source;
}

var stock = 7;
restock(addressof(&stock), 2);
restock(nullptr, 2);
println(stock, level(addressof(stock)), level(nullptr));
```

The program prints `9 9 0`. The call `addressof(&stock)` gives `restock` a writable pointer of type `ptr<&i32>`. The call `addressof(stock)` gives `level` a read-only pointer. Both functions check for `nullptr` before using `*` to access the value. Remove the check in `level` and run `carven check main.cv`.

## Obtain an address from C++

```carven
import <cstdint>;

#[cpp] ---
std::int32_t* counter_address() noexcept {
    static std::int32_t value = 7;
    return &value;
}
---

let pointer: ptr<&i32> = ::counter_address();

if pointer != nullptr {
    *pointer += 1;
    println(*pointer);
}
```

Run `carven run main.cv`. C++ keeps the counter in static storage. The program increments it to 8. Change the declaration to `ptr<i32>` and inspect the write diagnostic.

A pointer copy refers to the same object. Keep that object alive for as long as you use either pointer. Calling `addressof` does not extend a local variable’s lifetime. If a call can change the pointer, check it again before dereferencing it.

[All lessons](README.md) · Next [Process inventory requests](project.md)
