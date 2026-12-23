# Read, update, and transfer values

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/ownership.md)

Read the stock count, add two units and send all the units to a customer. After each call, can you still use `stock`?

```carven run
fn read_stock(stock: i32) -> i32 => stock;

fn restock(&stock: i32, amount: i32) {
    stock += amount;
}

fn dispatch(&&stock: i32) -> i32 => stock;

var stock = 7;
let snapshot = read_stock(stock);

restock(&stock, 2);
let sent = dispatch(&&stock);

stock = 1;

println(snapshot, sent, stock);
```

The program prints `7 9 1`. Look at how each call passes `stock`.

| Argument | Access | Effect |
| --- | --- | --- |
| `stock` | Read | `read_stock` reads 7. |
| `&stock` | Write | `restock` changes the count in place from 7 to 9. It needs a mutable variable. |
| `&&stock` | Take | `dispatch` takes the value 9. Assign a new value before reading `stock` again. |

Remove `stock = 1;` and run `carven check main.cv`. Which use of `stock` does the compiler flag?

## Keep a copy or hand over a value

```carven run
struct Order {
    label: String,
    quantity: i32,
}

let order = Order { label: "bolts", quantity: 3 };
let label = (&&order).label;
println(label);
```

The expression `(&&order).label` takes the entire order, then selects its label. To keep using the order, replace that expression with `order.label`. This copies the label. Both programs print `bolts`.

## Write twice to the same place

```carven run
fn replenish(&first: i32, &second: i32) {
    first += 2;
    second += 3;
}

var stock = 4;
replenish(&stock, &stock);
println(stock);
```

Both parameters refer to `stock`. The additions happen in order and produce 9. A call that reads a value and then takes that same value while the read is active would conflict. Finish the read in a separate statement first.

To update each array element, use a writable loop binding. The result is `5 7 9`.

```carven run
var counts = [3, 5, 7];

for &count in counts {
    count += 2;
}

println(counts[0], counts[1], counts[2]);
```

## Limit the lifetime of a view

```carven run
var text: String = "Carven";
if !text.is_empty() {
    let view = text.as_str();
    println(view);
}

text.append(" + C++");
println(text);
```

`view` refers to the storage owned by `text`. Try moving `append` above `println(view)` inside the braces. Changing the storage would invalidate a view you still need.

## Put the access mode on the receiver

```carven run
class Stock {
    units: i32,

    fn new(units: i32) -> Stock => { units: units };
    fn level(self) -> i32 => self.units;

    fn restock(&self, amount: i32) {
        self.units += amount;
    }

    fn dispatch(&&self) -> i32 => self.units;
}

var stock = Stock::new(7);
stock.restock(2);
println(stock, stock.level());

let sent = stock.dispatch();
println(sent);
```

Call `Stock::new` to create a stock record. The method declaration specifies what happens to that record. A method with `self` reads it, `&self` lets the method update it, and `&&self` transfers it to the method. Try calling `stock.level()` after `stock.dispatch()`.

## Transfer one binding

```carven run
fn finish(&&label: String) -> String => label;

let (label, count) = ("accepted" as String, 3);
let delivered = finish(&&label);
println(delivered, count);
```

The tuple has already been split into `label` and `count`. After you transfer `label`, you can still use `count`. The last example shows how a generic function can take a value and return it to the caller.

```carven run
fn relay<T>(&&value: T) -> T => value;

let label: String = "accepted";
let delivered = relay(&&label);
println(delivered);
```

[All lessons](README.md) · Next [Own text and borrow sequences](text.md)
