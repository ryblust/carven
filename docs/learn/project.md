# Process inventory requests

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/project.md)

Process four orders for lamps and desks. Save a receipt for each sale, mark orders as backordered when stock is insufficient, and report invalid quantities.

Before running the program, look at `catalog` and `requests`. Which orders should reduce the stock?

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

## Trace one order

The compiler prepares `catalog` once. The program updates a copy called `inventory`. The first order buys two of the three lamps. The second asks for two more, but only one remains. The function `purchase` checks the stock before subtracting, so the count stays at one.

The function `reserve` converts `OutOfStock` into `.Backorder`. The loop handles the other failures. It prints the receipts after it processes all four orders.

## Test the order limit

Four desks cost exactly 100,000, the maximum order amount. The program converts both the price and quantity to `i64` before multiplying them. Append the following test to `main.cv` and run `carven test main.cv`.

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

In `requests`, replace `(1usize, 4)` with `(1usize, 5)` and run `carven interpret main.cv`. Five desks exceed both the order limit and the stock on hand. Which check runs first? The last line should show `Stock: 1 4`.

[All lessons](README.md) · Next [Read a JSON stream](data-pipeline.md)
