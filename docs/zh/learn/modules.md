# 把程序拆成模块

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/modules.md)

先把计算逻辑放到单独的文件中，供程序的其他部分调用。接着，把定价规则打包，供其他工程使用。

## 调用另一个文件的函数

新建一个目录，准备两个文件。在 `math.cv` 里写下函数声明。

```carven
fn add(left: i32, right: i32) -> i32 => left + right;
```

在同一目录创建 `main.cv`。把导入语句放在文件开头，`using add` 让当前文件可以直接调用 `add`。

```carven
import math using add;

println(add(20, 22));
```

```sh
carven check main.cv
carven interpret main.cv
```

程序输出 `42`。命令只需指定 `main.cv`，编译器会根据导入找到 `math.cv`。

`import math` 从模块根目录查找。`import .math` 从当前模块所在目录查找。这里两种写法都能找到同一个文件。如果把两个文件一起移到子目录，可以用 `import .math using add;` 继续导入同目录下的函数。

在 `math.cv` 的末尾增加一个函数。

```carven
fn subtract(left: i32, right: i32) -> i32 => left - right;
```

用下面的代码替换 `main.cv`，同时导入两个函数。成组导入用 `}` 结尾，后面不用加分号。再次运行 `carven interpret main.cv`，应当看到 `42 16`。

```carven
import math using { add, subtract }

println(add(20, 22), subtract(20, 4));
```

## 通过 Craft 共享模块

一个 Craft 可以把多个模块放在同一个名字下，供其他代码导入。在另一个空目录中创建 `crafts/pricing/quote.cv`。这里 `pricing` 是 Craft 名，`quote` 是模块名。

```carven
private fn delivery(quantity: i32) -> i32 => if quantity >= 10 { 0 } else { 8 };

export fn total(price: i32, quantity: i32) -> i32 => price * quantity + delivery(quantity);
```

在与 `crafts` 目录同一级的位置创建 `main.cv`，然后在 `main.cv` 所在的目录运行 `carven interpret main.cv`。

```carven
import pricing::quote using total;

println(total(12, 3));
```

商品小计为 36，运费为 8，所以总价是 `44`。`delivery` 标有 `private`，只能在 `quote.cv` 中使用。没有可见性标记的函数可在整个 Craft 内使用。`total` 标有 `export`，所以外部程序可以从 `pricing::quote` 导入它。

把 `total` 的 `export` 去掉，运行 `carven check main.cv`，再恢复它。即使另一个模块导入了这个函数，也不能从那个模块再次导入它。

## 选择局部名称

```carven run
import std::core using String as Text;
import std::io using println as write_line;

let names: Vector<Text> = ["north", "south", "west"];
write_line(names.length(), names[1]);
```

在这个文件里，`Text` 和 `write_line` 分别是 `String` 和 `println` 的别名。两个原名默认都能使用。其他名字可能需要显式导入，例如[下一课](failures.md)用到的 `NumberParseError`。

[全部课程](README.md) · 下一课 [失败处理与恢复](failures.md)
