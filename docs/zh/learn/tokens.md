# 在编译期给字符分类

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/tokens.md)

把 `a = 1` 拆成三个记号，分类工作在编译期完成。程序跳过空格，把 ASCII 数字归为字面量，把等号归为标点，其余字符都当作标识符。这套规则只用于本练习。[Carven 的标识符](../language/lexical.md)使用 ASCII 字符。

安装 Carven 后，把下面的程序保存为 `tokens.cv`，在文件所在目录执行 `carven interpret tokens.cv`。

```carven run
import std::ascii using is_digit;

private enum TokenKind {
    Identifier,
    Punctuation,
    Literal,
}

private const fn tokenize(source: str) -> Vector<TokenKind> {
    var tokens = Vector<TokenKind>::with_capacity(source.byte_length());
    for ch in source.chars {
        if ch == ' ' => continue;
        tokens.push(
            match ch {
                '=' => .Punctuation,
                _ if is_digit(ch) => .Literal,
                _ => .Identifier,
            }
        );
    }
    return tokens;
}

private const tokens = tokenize("a = 1");
println(tokens);
```

程序按输入顺序打印三个记号。

```text
[
    TokenKind::Identifier,
    TokenKind::Punctuation,
    TokenKind::Literal,
]
```

## 为什么五个字节只得到三个记号？

在 `tokenize` 函数里输入 `source.`，看看编辑器给出的补全建议。`byte_length()` 统计 UTF-8 字节数，`chars` 让循环逐个读取 Unicode 标量值。循环跳过两个空格，只调用三次 `push`。

每个字符至少占用一个字节，因此记号的数量不会超过输入的字节数。用 `with_capacity` 按这个上限预留空间时，向量仍然是空的。每次调用 `push` 才会增加一个记号。

## 换一个输入试试

把输入字符串中的 `a` 换成 `温`。输入占用的空间变成了七个字节，结果仍然是原来的三个记号。再把 `1` 换成 `12`，猜猜会得到几个记号。

`const fn` 表示函数可以静态执行。`const tokens` 要求在编译期算出这次调用的结果。恢复原来的输入，再把 `private const tokens` 改为 `let tokens`，让同一个函数在运行时执行。打印结果保持不变。

[全部课程](README.md) · 下一课 [异步工作流](async.md)
