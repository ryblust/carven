# 格式化与打印

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/formatting.md)

把订单号补足四位，金额保留两位小数。把状态提示和订单结果分开输出，方便其他程序读取结果。

## 分开输出结果和提示

```carven run
println("quantity", 3, true);
println();
eprintln("status", "ready");
```

`println` 用空格分隔参数并在末尾换行。没有参数时打印空行。`eprintln` 把状态信息写到标准错误流。

## 设置订单格式

```carven run
let id = 42;
let amount = 12.5;
let message = f"Order {id:04}: {amount:.2f}";
println(message);
```

在字符串前加 `f`，把表达式放进花括号里，就能得到一个 `String`。这里的 `:04` 在订单号前补零，凑足四位。`:.2f` 让金额保留两位小数。结果为 `Order 0042: 12.50`。要输出花括号本身，连续写两次即可。

## 逐项追加

```carven run
var report: String = {};

for index in 0..3 {
    report.append_format(f"[{index}]");
}

println(report);
```

这里输出 `[0][1][2]`。`append_format` 接受 `f` 字符串，追加已有文本用 `append`。插值表达式从左到右各执行一次。试着把当前长度读到局部变量，再追加这个数字。要追加已有内容，可以先复制一份。

[全部课程](README.md) · 下一课 [把程序拆成模块](modules.md)
