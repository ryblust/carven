# 运行第一个程序

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/first-program.md)

每件商品售价 12 元，买三件一共要付多少钱？程序以分为单位计算，因此单价写作 1200。先用解释器算出总价，再把同一段代码编译成原生程序。

[安装 Carven](../toolchain/install.md) 后，在空目录中打开终端。运行下面的命令，确认输出为 `carven 0.2.0`。

```sh
carven --version
```

## 写一个文件并运行

把下面的代码保存为 `main.cv`。前两行用 `let` 定义单价和数量，最后一行用 `*` 把两者相乘，再用 `println` 打印总价。每条语句都以分号结尾。

```carven run
let unit_price = 1200;
let quantity = 3;
println("Order total:", unit_price * quantity);
```

```sh
carven interpret main.cv
```

程序会打印 `Order total: 3600`。把 `quantity` 从 `3` 改成 `4`，保存文件后再次运行这条命令。这次应当看到 `Order total: 4800`。

## 检查程序并查看 C++

```sh
carven check main.cv
carven compile --stdout main.cv
carven run main.cv
```

第一条命令检查代码。这个程序通过检查时，终端不会显示任何消息。第二条命令显示 Carven 生成的 C++ 代码。最后一条命令构建并运行原生程序，输出仍是 `Order total: 4800`。

删掉最后一个分号，执行 `carven check main.cv`，在提示中找到错误位置。补回分号，再检查一次。

## 用 main 作为程序入口

刚才的程序直接执行文件顶层的语句。你也可以把这些语句放进名为 `main` 的函数里。用下面的代码替换 `main.cv` 的全部内容，再运行 `carven interpret main.cv`。

```carven run
fn main() {
    let unit_price = 1200;
    let quantity = 3;
    println("Order total:", unit_price * quantity);
}
```

这次 `quantity` 又是 3，所以程序打印 `Order total: 3600`。

每个程序只需一个入口。假如文件里只有 `const price = 1200;` 这条声明，它能通过 `carven check`，但没有可运行的入口。加上一条 `println(price);` 或定义 `main`，就能运行了。

[全部课程](README.md) · 下一课 [命名与更新值](values.md)
