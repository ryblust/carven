# 使用原生指针

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/pointers.md)

先通过指针修改库存，再把空指针传给同一个函数，看看为什么要先判空。

## 取得存储位置的地址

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

程序输出 `9 9 0`。`addressof(&stock)` 把一个类型为 `ptr<&i32>` 的可写指针传给 `restock`。`addressof(stock)` 则把只读指针传给 `level`。两个函数都会先判断指针是否为空，再用 `*` 访问它指向的值。删掉 `level` 里的判空语句，再运行 `carven check main.cv`。

## 从 C++ 取得地址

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

执行 `carven run main.cv`。计数器位于 C++ 静态存储中。程序把它加到 8。将类型改为 `ptr<i32>`，查看写入操作的诊断。

复制指针后，两个指针仍指向同一个对象。使用任一指针时，对象都必须仍然有效。`addressof` 不会延长局部变量的生命周期。如果函数调用可能改变指针的值，解引用前要重新判空。

[全部课程](README.md) · 下一课 [批量处理库存请求](project.md)
