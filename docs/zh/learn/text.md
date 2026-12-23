# 文本存储与借用视图

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/text.md)

先拼出一条消息，再保存副本、借用原文的视图。修改消息后，副本和视图分别会怎样？

## 拼接文本

```carven run
var title: String = "Carven";
title.append(" language");
let snapshot = title;
title.push('!');

println(snapshot);
println(title);
```

`String` 拥有自己的文本。追加一段文本用 `append`，追加一个字符用 `push`。第一行打印的是之前保存的副本，所以只有第二行末尾有 `!`。`str` 视图则直接借用原文。

路径可以用原始字符串，内容有引号时可以用井号定界，多行文本可以用三引号。观察输出里的缩进。

```carven run
let path = r"C:\tools\bin\";
let quoted = r#"{"name": "{name}"}"#;
let message = """
    Hello
      Carven
    World
""";

println(path);
println(quoted);
println(message);
```

## 保持来源有效

把这个例子保存为 `main.cv`，运行 `carven check main.cv`。编译器会指出 `append` 不能修改原文，因为下一行还要通过 `view` 读取它。

```carven
var text: String = "hello";
let view = text.as_str();
text.append("!");
println(view);
```

要把原文再追加一次，可以保留副本。输出为 `hellohello`。

```carven run
var text: String = "hello";
let copy = text;
text.append(copy);
println(text);
```

## 统计字节或遍历字符

```carven run
let text = "A我";
println(text.byte_length());

for scalar in text.chars {
    println(scalar);
}

let bytes = text.bytes;
for index in 0..text.byte_length() {
    println(index, bytes[index]);
}
```

`A我` 占四个 UTF-8 字节，包含两个 Unicode 标量值。`.chars` 逐个访问这两个值。用 `bytes[1]` 查看下标 1 的字节，结果为 230，即“我”的首字节。

## 借用一段元素

```carven run
fn sum(values: [i32]) -> i32 {
    var result = 0;

    for value in values {
        result += value;
    }

    return result;
}

let values = [2, 4, 6];
let middle = values.slice(1, 3);
println(sum(values), sum(middle));
```

`[i32]` 表示由 `i32` 元素组成的切片。`slice(1, 3)` 借用下标 1 和 2 处的元素，因此程序输出 `12 10`。使用切片期间，原集合必须仍然有效。

## 把报告按行拆开

```carven run
import std::utf using lines;

let result = lines("alpha\n\ngamma\n");
println(result.length(), result[0], result[2]);
println(result[1].is_empty());
```

`lines` 为每一行返回独立的字符串。中间的空行也算一行。`gamma` 后面的换行符只表示这一行结束，不会多出一行。删掉最后一个换行符，再看看输出。

[全部课程](README.md) · 下一课 [格式化与打印](formatting.md)
