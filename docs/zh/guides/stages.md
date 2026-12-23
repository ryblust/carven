# 选择计算阶段

在程序启动前算出一批商品的总价作为基准。运行时，用同一个函数计算新一批商品的总价，看看两者相差多少。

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

第一批商品的总价为 42，第二批为 44，所以程序打印 `2`。用 `const fn` 声明 `total`，表示编译器可以提前执行这个函数。用 `const` 声明 `baseline`，表示第一批商品的总价必须在编译期算出。改动第二组价格，再运行一次看看。

预先给出的价格表和从网络接收的价格表都能使用这段算法。宿主决定求值时可用的操作。参阅[编译期计算](../learn/constants.md)和[执行与宿主服务](../compiler/execution.md)。
