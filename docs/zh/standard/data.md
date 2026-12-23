# 结构化数据

[标准库](README.md) · [std::json](../../standard/api/json.md) · [std::toml](../../standard/api/toml.md) · [English](../../standard/data.md)

## 读取文档

只想检查 JSON 或 TOML 文档的语法时，调用 `validate`。如果还要读取文档里的值，用 `parse` 得到解析树。输入是字节序列时，`validate_bytes` 和 `parse_bytes` 还会检查 UTF-8 编码。

```carven run
import std::json using JSONValue;
import std::toml using TOMLValue;

let data = JSONValue::parse("{\"port\":8080}")?;
let config = TOMLValue::parse("port = 8080")?;
println(data.get_i64("port")?);
println(config.get("port")?.as_i64()?);
```

两次调用都输出 `8080`。合法的文档仍然可能缺少某个必需的键，或使用了不同的值类型。按操作所处的阶段处理失败。

| 阶段 | 失败 | 信息 |
| --- | --- | --- |
| 解码字节 | `std::utf` 的 `UTF8Error` | 非法或不完整的字节序列 |
| 读取语法 | `JSONParseError`、`TOMLParseError` | 错误类别与从零开始的字节偏移，输入末尾的偏移等于字节长度 |
| 访问、修改或序列化 | `JSONValueError`、`TOMLValueError` | 类型不符、缺少键、下标越界或嵌套过深。JSON 还会报告数值转换失败 |

用 `kind()` 选择转换方式。`get(key)` 和 `at(i)` 按值返回。对较大的文档，遍历 `members()` 和 `elements()` 返回的借用切片可避免复制子树。`as_str()` 借用文本，`as_string()` 返回拥有文本的字符串。修改树前先结束借用。

## JSON

```carven run
import std::json using encode;

struct Reading { id: i32, valid: bool }

let data = encode(Reading { id: 7, valid: true })?;
println(data.to_json()?);
```

`encode` 递归转换布尔值、文本、整数、浮点数、序列和结构体。结构体按字段声明名生成对象。需要换名时可创建 `JSONValue::object()`，用 `set` 指定每个键。数组用 `::array()` 和 `push` 构造。

- `append_member` 保留重复键。`get` 返回最后一个匹配成员，`set` 更新该成员或追加新成员，`erase` 删除全部匹配项并返回删除数。
- `number_text()` 借用原始数字拼写。转换为整数要求整数语法且值在范围内。`real` 要求有限浮点数。`decode_string` 解码完整的单个带引号 JSON 字符串。

## TOML

TOML 文档以表为根。逐个键访问嵌套表。整数使用 `i64`，浮点数使用 `f64`。对于带偏移的日期时间、本地日期时间、日期或时间，检查 `kind()` 后读取 `date_time_text()`。解析阶段拒绝重复键和表的重复定义。

用 `TOMLValue::table()` 创建表，以 `set` 填表、`push` 填数组，最后对根表调用 `to_toml()?`。写出时会重新处理引号和布局。若需保留注释或原始拼写，请另存输入。两种格式的嵌套上限均为 64 层。
