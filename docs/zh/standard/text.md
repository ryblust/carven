# 文本与 UTF-8

[标准库](README.md) · [std::utf](../../standard/api/utf.md) · [std::ascii](../../standard/api/ascii.md) · [English](../../standard/text.md)

## 选择单位

按位置切分 UTF-8 文本时，要用字节偏移量。一个 Unicode 标量值占一到四个字节，屏幕上的一个字符还可能由多个标量值组成。例如，`温= 21 ` 中的 `温` 占三个字节，所以等号的字节偏移量是 3。

```carven run
import std::utf using { split_once_char, trim_ascii }

let pair = split_once_char("温= 21 ", '=');
if pair.found {
    println(pair.before.byte_length());
    println(trim_ascii(pair.after));
}
```

| 任务 | 操作 |
| --- | --- |
| 查询字节数或判空 | `text.byte_length()` 返回 `usize`，`text.is_empty()` 返回 `bool` |
| 读取单个字节 | 用下标访问 `text.bytes` 借用的 `[u8]` |
| 遍历标量值 | `for ch in text.chars` 依次解码每个 `char` |
| 截取文本 | `substring(text, start, end)?` 借用 `[start, end)` 范围的字节。越界或切断标量时产生 `TextSliceError` |

通过 `str` 或 `value.as_str()` 读取文本。用 `String::new()` 创建空字符串，用 `String::from_str(text)` 取得拥有文本的值。对可写的 `String`，`push(ch)` 追加标量，`append(text)` 追加文本，`append_format(f"{count}")` 追加格式化结果，`clear()` 清空内容。修改所有者之前先结束对字节和文本视图的使用。

## 查找与切分

- `find` 返回第一次匹配的 `.Found(字节偏移)` 或 `.Missing`。只需要判断时使用 `contains`、`starts_with` 或 `ends_with`。
- `split_once` 返回借用的 `before` 和 `after` 视图及 `found` 标记。`split` 返回 `Vector<String>`。文本分隔符必须非空。单个标量可用 `split_once_char` 或 `split_char`。
- `TextSplitCursor::new(text, separator)?` 或 `::by_char(text, ch)` 保留空字段。每次调用 `next()` 借用一个字段。`LineCursor::new(text)` 识别 LF 和 CRLF，末尾换行不额外产生空行。`lines` 收集拥有内容的各行。
- `trim_ascii` 去除首尾 ASCII 空白。`std::ascii` 的分类函数、`hex_value`、`to_lower` 和 `to_upper` 接受 `u8` 和 `char`。大小写转换保留原类型，非 ASCII 值保持不变。

## 解码外部字节

`str::from_utf8(bytes)?` 校验后返回视图，`String::from_utf8(bytes)?` 返回拥有内容的字符串。`char::from_u32(n)?` 遇到代理码点或超过 `0x10ffff` 的值时产生 `UnicodeScalarError`。仅当已知输入合法时才使用 `from_utf8_unchecked` 或 `from_u32_unchecked`。

`validate_utf8` 检查完整缓冲区。处理流时，跨块保留同一个 `UTF8Validator`。调用 `feed(bytes)?` 或 `push(byte)?`，在输入结束时调用 `check_complete()?` 检查末尾是否截断。`UTF8Error` 记录错误种类、字节偏移和序列起点。

`decode_utf8_prefix` 读取一个标量及其字节数，空输入返回 `.End`。编码时保存 `encode_utf8(ch)` 的结果，在借用 `encoded_bytes(result)` 期间保持该结果有效。
