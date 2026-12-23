# Structured data

[Standard library](README.md) · [std::json](api/json.md) · [std::toml](api/toml.md) · [中文](../zh/standard/data.md)

## Read a document

To check the syntax of a JSON or TOML document, call `validate`. To look up values in the document, call `parse` and keep the resulting tree. When the input is a byte sequence, `validate_bytes` and `parse_bytes` also check the UTF-8 encoding.

```carven run
import std::json using JSONValue;
import std::toml using TOMLValue;

let data = JSONValue::parse("{\"port\":8080}")?;
let config = TOMLValue::parse("port = 8080")?;
println(data.get_i64("port")?);
println(config.get("port")?.as_i64()?);
```

Both calls print `8080`. A valid document can still omit a required key or use a different value type. Handle failures at the operation that can produce them.

| Stage | Failure | Information |
| --- | --- | --- |
| Decode bytes | `UTF8Error` from `std::utf` | Invalid or incomplete byte sequence |
| Read syntax | `JSONParseError`, `TOMLParseError` | Error kind and zero-based byte offset. End of input has offset equal to the byte length |
| Access, edit, or serialize | `JSONValueError`, `TOMLValueError` | Wrong kind, missing key, invalid index or excessive depth. JSON also reports numeric conversion failures |

Use `kind()` to select a conversion. `get(key)` and `at(i)` return values. For large documents, iterate the borrowed slices from `members()` and `elements()` to avoid copying subtrees. `as_str()` borrows text, while `as_string()` returns an owned string. Finish using borrowed data before modifying the tree.

## JSON

```carven run
import std::json using encode;

struct Reading { id: i32, valid: bool }

let data = encode(Reading { id: 7, valid: true })?;
println(data.to_json()?);
```

`encode` recursively maps booleans, text, integers, floats, sequences and structs. A struct produces an object with its declared field names. To choose different keys, build `JSONValue::object()` and supply each name with `set`. Use `::array()` and `push` for arrays.

- `append_member` preserves duplicate keys. `get` reads the last matching member, `set` updates that member or appends a new one, and `erase` removes all matches and returns their count.
- `number_text()` borrows the original number spelling. Integer conversions require integer syntax and a value within range. `real` requires a finite float. `decode_string` decodes exactly one quoted JSON string.

## TOML

A TOML document has a table root. Traverse nested tables one key at a time. Integer values use `i64`, floating values use `f64`. For an offset date-time, local date-time, date, or time, check `kind()` and read `date_time_text()`. Duplicate keys and redefined tables fail during parsing.

Start with `TOMLValue::table()`, fill the table with `set` and arrays with `push`, then call `to_toml()?` on the root table. The writer emits the values with its own quoting and layout. Keep the input separately if you need comments or exact spelling. Both formats limit nesting to 64 levels.
