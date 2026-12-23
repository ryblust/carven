# Text and UTF-8

[Standard library](README.md) · [std::utf](api/utf.md) · [std::ascii](api/ascii.md) · [中文](../zh/standard/text.md)

## Choose a unit

A byte offset tells you where to split UTF-8 text. One Unicode scalar takes one to four bytes, and one visible character can contain several scalars. In `温= 21 `, the character `温` takes three bytes. The equals sign starts at byte offset 3.

```carven run
import std::utf using { split_once_char, trim_ascii }

let pair = split_once_char("温= 21 ", '=');
if pair.found {
    println(pair.before.byte_length());
    println(trim_ascii(pair.after));
}
```

| Task | Operation |
| --- | --- |
| Count bytes or check for zero bytes of content | `text.byte_length()` returns `usize`. `text.is_empty()` returns `bool` |
| Read an individual byte | Index `text.bytes`, a borrowed `[u8]` |
| Visit scalar values | `for ch in text.chars` decodes each `char` in order |
| Extract text | `substring(text, start, end)?` borrows bytes in `[start, end)`. Invalid bounds or a split scalar produce `TextSliceError` |

Read text through `str` or `value.as_str()`. Use `String::new()` to start empty or `String::from_str(text)` for an owned value. On a writable `String`, `push(ch)` appends a scalar, `append(text)` appends a view, `append_format(f"{count}")` appends formatted output, and `clear()` empties the value. Finish reading borrowed bytes and text before changing their owner.

## Search and split

- `find` returns `.Found(byte_offset)` for the first match or `.Missing`. Use `contains`, `starts_with` or `ends_with` for a Boolean result.
- `split_once` returns borrowed `before` and `after` views with a `found` flag. `split` returns a `Vector<String>`. A text separator must be nonempty. Use `split_once_char` or `split_char` for a scalar separator.
- `TextSplitCursor::new(text, separator)?` or `::by_char(text, ch)` preserves empty fields. Call `next()` for one borrowed field at a time. `LineCursor::new(text)` handles LF and CRLF and skips the extra empty field after a final newline. `lines` collects owned lines.
- `trim_ascii` trims ASCII whitespace. The predicates, `hex_value`, `to_lower`, and `to_upper` in `std::ascii` accept `u8` and `char`. Case conversion preserves the input type and leaves non-ASCII values unchanged.

## Decode external bytes

Use `str::from_utf8(bytes)?` for a checked view and `String::from_utf8(bytes)?` for an owned result. `char::from_u32(n)?` rejects surrogate code points and values above `0x10ffff` with `UnicodeScalarError`. Use `from_utf8_unchecked` and `from_u32_unchecked` only with inputs already known to be valid.

`validate_utf8` checks a complete buffer. For a stream, retain one `UTF8Validator` across chunks. Call `feed(bytes)?` or `push(byte)?`, then `check_complete()?` at end of input to catch a truncated final sequence. `UTF8Error` records the error kind, byte offset and sequence start.

`decode_utf8_prefix` reads one scalar and its byte count, or returns `.End` on empty input. To encode a scalar, keep the result of `encode_utf8(ch)` alive while borrowing `encoded_bytes(result)`.
