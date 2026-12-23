# 用函数组织计算

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/functions.md)

用一个函数计算三件商品的总价，再用另一个函数扣除优惠金额。

```carven run
fn line_total(price: i32, quantity: i32) -> i32 => price * quantity;

fn discount(total: i32) => total - 3;

println(discount(line_total(12, 3)));
```

程序先调用 `line_total(12, 3)` 得到 36，再调用 `discount(36)`，最后打印 `33`。

用 `fn` 声明函数，每个参数都要写明名称和类型。`line_total` 用 `-> i32` 指定返回类型。`discount` 省略了这个标注，编译器会根据 `=>` 后面的表达式推导返回类型。

## 决定运费

```carven run
fn delivery(total: i32) -> i32 {
    if total >= 100 => return 0;

    return 8;
}

println(delivery(36));
```

订单金额为 36 时，运费是 8。金额达到 100 时，函数执行 `return 0`，免收运费。下面用 `if` 表达式写出同一条规则，程序输出 `8 0`。

```carven run
fn delivery(total: i32) -> i32 => if total >= 100 { 0 } else { 8 };

println(delivery(36), delivery(120));
```

也可以让函数直接打印结果。

```carven run
fn show_total(total: i32) => println("Total:", total);

show_total(36);
```

## 返回相关的值

```carven run
fn delivery(total: i32) -> i32 => if total >= 100 { 0 } else { 8 };
fn amount((price, quantity): (i32, i32)) -> i32 => price * quantity;
fn price_and_delivery(total: i32) -> (i32, i32) => (total, delivery(total));

let (items, shipping) = price_and_delivery(amount((12, 3)));
println(items, shipping, items + shipping);
```

`amount` 接受一个元组，把其中的两个值分别命名为 `price` 和 `quantity`。`price_and_delivery` 也返回一个元组。调用方拆出商品小计和运费，再算出合计，最终输出 `36 8 44`。

## 读取程序参数

要读取命令行参数，给 `main` 加上参数 `args`。把程序保存为 `main.cv`，然后在终端运行。

```carven run
fn main(args) {
    println("Arguments:", args.length());
    for argument in args {
        println("Argument:", argument);
    }
}
```

```sh
carven interpret main.cv -- Ada Lin
```

`--` 后面的 `Ada` 和 `Lin` 会作为两个参数传入。改用 `-- "Ada Lin"` 再运行一次，程序收到的就是一个含空格的参数。

[全部课程](README.md) · 下一课 [记录与集合](aggregates.md)
