# Lexical syntax and literals

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/language/lexical.md)

## Source text

Save source files as UTF-8. Start an identifier with an ASCII letter or `_`. Subsequent characters can also be digits. You can use Chinese characters in comments, strings and C++ header names. Naming conventions do not affect whether an identifier is valid.

Whitespace includes spaces, tabs, LF, CR, and CRLF. Line comments run from `//` to the line end. Ordinary Carven source has no block comments. A `#[cpp]` payload is treated as opaque bytes.

See the [keyword index](keywords.md) for reserved keywords, contextual uses, and naming restrictions.

## Numbers

| Form                 | Examples                 |
| -------------------- | ------------------------ |
| Decimal integer      | `42`, `42i64`, `10usize` |
| Hexadecimal          | `0xff`, `0XFFu32`        |
| Binary               | `0b1010`                 |
| Octal                | `0o17`                   |
| Decimal fraction     | `1.25`, `1.25f32`        |
| Exponent             | `1e3`, `1.5E-2`          |
| Floating suffix only | `1f32`, `1f64`           |

Signs are prefix operators. Suffixes immediately follow the literal. Integer suffixes use the [integer type names](types.md); floating suffixes are `f32` and `f64`. There are no C++ `f`, `l`, or `ul` suffixes or digit separators. A decimal-point form requires decimal digits on both sides of the point.

Integer suffixes `ns`, `us`, `ms`, and `s` construct the ordinary `Duration` type from `std::time`, as in `100ms` or `2s`. Decimal, hexadecimal, binary, and octal integer spellings accept these suffixes. Scaling to `i64` nanoseconds is checked during compilation. The literal needs no import; naming `Duration` explicitly requires its ordinary import from `std::time`. See [time](../standard/async.md).

## Characters and strings

Character literals use single quotes and decode to exactly one Unicode scalar. Ordinary strings use double quotes. Escapes are `\'`, `\"`, `\\`, `\n`, `\t`, `\r`, `\0`, and `\u{...}`. Unicode escapes contain one to six hexadecimal digits, at most U+10FFFF, excluding surrogates U+D800..U+DFFF. There is no `\xNN`, `\uXXXX`, or `\UXXXXXXXX`.

Character and single-line string literals end on their starting line. Ordinary strings also support multiline `"""..."""`; raw strings use `r"..."`, `r#"..."#`, or corresponding triple-quote forms. Raw bodies preserve backslashes and braces without escapes or interpolation. Matching hashes distinguish the closing delimiter from body text. No Unicode normalization or adjacent-literal concatenation occurs. The [multiline layout rules](text.md) define boundaries, common indentation, and line-ending normalization.

```carven
const scalar = '我';
const text = "第一行\n第二行";
const nul = "a\0b";
```

The c in `c"..."` must touch the quote. The result is native `const char*`; decoded interior NUL is invalid. C strings have only the single-line escaped form; `c "..."`, raw forms, multiline forms, and combined prefixes are not C string literals.

`f"..."` and multiline `f"""..."""` produce an owning `String`. `{{` and `}}` represent literal braces. Holes contain ordinary expressions and optional `:` format specifications; dynamic width and precision also use holes. Only a top-level hole colon distinct from `::` begins a format specification. Holes may contain parentheses, strings, nested interpolation, and ordinary newlines. Empty holes are invalid. Decoded escapes are not rescanned as interpolation delimiters. Prefixes must be adjacent to delimiters; `r` and `f` are identifiers elsewhere, and `fr`, `rf`, or `cr` are not combined string forms.

## C++ headers and source fragments

After import, `<...>` or `"..."` is a dedicated nonempty header-name token. Whitespace or line comments may intervene. Header names do not decode escapes or interpolate, and cannot contain line terminators or NUL.

```carven
import <cstdint>;

#[cpp] ---
int native_answer() {
    return 42;
}
---
```

`#[cpp]` permits no internal whitespace. It is followed by at least one space or tab, at least three hyphens, then a newline. The closing fence occupies its own line, may be indented, and has exactly as many hyphens as the opening fence. A matching line closes the fragment even if it appears inside a C++ string or comment. The payload may be empty. No semicolon follows the fence.

## Delimiters and disambiguation

Module imports form a contiguous prefix at the start of a file. A function block body has no trailing semicolon; `=> expression;` does. Bindings, assignments, transfers, and ordinary expression statements end in semicolons. Value branches of if, match, and try yield a final expression; this is not an implicit return from an ordinary function block.

Assignment and increment/decrement are statement actions, not expressions. Increment/decrement use prefix form. There are no standalone `{ ... }` block statements or type-alias declarations. Parentheses distinguish grouping, tuples, and unit: `(value)`, `(value,)`, and `()`.

In expression positions, `{ field: value }` and `{}` are contextual constructions whose type comes from the expected type. At the start of a match or catch arm body, a `{` followed by `IDENTIFIER :` or `...` begins a construction, while any other leading brace, including `{}`, begins a branch block; write `({})` for an empty construction arm. A `{` after a function header, an `if` condition, or `try` begins a block. The parser decides from tokens alone, without name or type lookup. `&` and `&&` mark access in parameter and argument positions. In ordinary expressions, `&&` may mean Take or binary logical and according to position. Lexing uses maximal munch; type parsing handles consecutive `>` in template types.

`..` and `..=` are each recognized as one maximal-munch token, denoting half-open and closed ranges. Range expressions require both bounds; omitted bounds are allowed only in range patterns.
