# 批量处理库存请求

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/project.md)

处理四笔购买台灯和书桌的订单。成交时保存收据，库存不足时登记待补货的订单，数量无效时报告原因。

运行前先看看 `catalog` 和 `requests`，判断哪些订单会扣减库存。

```carven run
struct Receipt {
    item: String,
    quantity: i32,
    amount: i64,
}

struct InvalidQuantity {
    requested: i32,
}

struct OutOfStock {
    requested: i32,
    available: i32,
}

struct OrderLimit {
    amount: i64,
    limit: i64,
}

enum OrderResult {
    Paid(Receipt),
    Backorder(OutOfStock),
}

const order_limit: i64 = 100000;

class Stock {
    name: String,
    price: i32,
    units: i32,

    const fn new(name: str, price: i32, units: i32) -> Stock {
        assert(price >= 0 && units >= 0, "catalog values must be nonnegative");
        return { name: name as String, price: price, units: units };
    }

    const fn remaining(self) -> i32 => self.units;

    const fn purchase(&self, quantity: i32) -> Receipt throw InvalidQuantity + OrderLimit + OutOfStock {
        if quantity <= 0 => throw InvalidQuantity { requested: quantity };

        let amount = (self.price as i64) * (quantity as i64);
        if amount > order_limit => throw OrderLimit { amount: amount, limit: order_limit };

        if quantity > self.units => throw OutOfStock { requested: quantity, available: self.units };

        self.units -= quantity;
        return { item: self.name, quantity: quantity, amount: amount };
    }
}

private const fn reserve(&stock: Stock, quantity: i32) -> OrderResult => try {
    .Paid(stock.purchase(quantity)?)
} catch {
    OutOfStock(error) => .Backorder(error),
};

const catalog: Vector<Stock> = [
    Stock::new("Lamp", 1200, 3),
    Stock::new("Desk", 25000, 4),
];

var inventory = catalog;
let requests = [(0usize, 2), (0usize, 2), (1usize, 4), (0usize, 0)];
var paid: Vector<Receipt> = [];

for (index, quantity) in requests {
    try {
        match reserve(&inventory[index], quantity)? {
            .Paid(receipt) => paid.push(receipt),
            .Backorder(error) => println("Backorder:", error.requested, error.available),
        }
    } catch {
        InvalidQuantity(error) => println("Invalid quantity:", error.requested),
        OrderLimit(error) => println("Order limit:", error.amount, error.limit),
    }
}

var total: i64 = 0;
for receipt in paid {
    println(f"{receipt.item}: {receipt.quantity} units, {receipt.amount}");
    total += receipt.amount;
}

println("Paid:", paid.length(), "Total:", total);
println("Stock:", inventory[0].remaining(), inventory[1].remaining());
```

```text
Backorder: 2 1
Invalid quantity: 0
Lamp: 2 units, 2400
Desk: 4 units, 100000
Paid: 2 Total: 102400
Stock: 1 0
```

## 跟踪一笔订单

编译器提前生成 `catalog`。程序运行时，库存变化只记在副本 `inventory` 上。第一笔订单买走三盏灯中的两盏。第二笔又要买两盏，但只剩一盏。`purchase` 会先检查库存是否足够，再决定是否扣减，所以库存仍是一盏。

`reserve` 把 `OutOfStock` 转换为 `.Backorder`。其余失败交给循环里的 `catch` 处理。等四笔订单全部处理完，程序才会打印收据。

## 测试订单限额

四张书桌的总价为 100000，正好达到订单限额。计算总价时，程序先把单价和数量都转换为 `i64`，再做乘法。把下面的测试追加到 `main.cv` 末尾，运行 `carven test main.cv`。

```carven
const test "order limit is inclusive" {
    var inventory = catalog;

    let receipt = try {
        inventory[1].purchase(4)?
    } catch {
        _ => fail("purchase at the limit must succeed"),
    };

    check(receipt.amount == order_limit);
    check(inventory[1].remaining() == 0);
    check(catalog[1].remaining() == 4);
}
```

在 `requests` 中把 `(1usize, 4)` 改成 `(1usize, 5)`，再运行 `carven interpret main.cv`。买五张桌子既超过订单限额，也超过库存。程序先检查哪一项？最后一行应为 `Stock: 1 4`。

[全部课程](README.md) · 下一课 [读取 JSON 输入流](data-pipeline.md)
