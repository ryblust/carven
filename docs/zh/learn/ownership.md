# 读取、修改与转移值

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/ownership.md)

先查库存，再补两件货，最后把库存全部发给顾客。每次调用后，还能继续使用 `stock` 吗？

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

程序输出 `7 9 1`。注意三次调用传入 `stock` 时的写法。

| 实参 | 访问方式 | 调用结果 |
| --- | --- | --- |
| `stock` | 读取（Read） | `read_stock` 读到 7。 |
| `&stock` | 写入（Write） | `restock` 直接把库存从 7 改为 9，因此需要可写的变量。 |
| `&&stock` | 转移（Take） | `dispatch` 取走值 9。再次读取 `stock` 之前，需要给它重新赋值。 |

删掉 `stock = 1;`，运行 `carven check main.cv`，看看编译器指出了哪一处读取。

## 保留副本还是交出值

```carven run
struct Order {
    label: String,
    quantity: i32,
}

let order = Order { label: "bolts", quantity: 3 };
let label = (&&order).label;
println(label);
```

`(&&order).label` 先取走整个订单，再取出标签。想继续使用订单，可以改写成 `order.label`，这样只会复制标签。两种写法都输出 `bolts`。

## 两次写入同一个位置

```carven run
fn replenish(&first: i32, &second: i32) {
    first += 2;
    second += 3;
}

var stock = 4;
replenish(&stock, &stock);
println(stock);
```

两个参数都指向 `stock`，两次加法按顺序执行，结果为 9。如果同一次调用先读取一个值，又在读取仍有效时拿走它，就会冲突。可以先用单独一条语句完成读取。

要逐个修改数组元素，给循环变量加上写入标记。结果为 `5 7 9`。

```carven run
var counts = [3, 5, 7];

for &count in counts {
    count += 2;
}

println(counts[0], counts[1], counts[2]);
```

## 限定视图的使用范围

```carven run
var text: String = "Carven";
if !text.is_empty() {
    let view = text.as_str();
    println(view);
}

text.append(" + C++");
println(text);
```

`view` 引用 `text` 拥有的存储。试着把 `append` 移到花括号里的 `println(view)` 之前。修改存储可能使接下来还要用的视图失效。

## 在接收者上声明访问方式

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

用 `Stock::new` 创建库存对象。方法声明里的 `self` 表示读取对象，`&self` 表示可以修改对象，`&&self` 表示把对象转移给方法。调用时直接写 `stock.dispatch()` 就会转移对象。试试在它之后调用 `stock.level()`。

## 转移拆分后的一个值

```carven run
fn finish(&&label: String) -> String => label;

let (label, count) = ("accepted" as String, 3);
let delivered = finish(&&label);
println(delivered, count);
```

元组已经拆成了 `label` 和 `count` 两个变量。转移 `label` 后，仍然可以使用 `count`。最后一个例子展示了泛型函数如何接收转移过来的值，再把它返回给调用方。

```carven run
fn relay<T>(&&value: T) -> T => value;

let label: String = "accepted";
let delivered = relay(&&label);
println(delivered);
```

[全部课程](README.md) · 下一课 [文本存储与借用视图](text.md)
