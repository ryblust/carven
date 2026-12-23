# Diagnostics and formatting

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/toolchain/diagnostics.md)

Start with `carven check` to find errors. Use `lint` to look for improvements and `fix --dry-run` to preview edits. Try the commands below in a project created with `carven init`. Only the last command changes your source file.

```sh
carven check --json src/main.cv
carven lint --json src/main.cv
carven fix --dry-run src/main.cv
carven format src/main.cv
carven format check src
carven format write src/main.cv
```

## Read a diagnostic

Start at the highlighted expression in the reported file. Follow related locations to the declaration, an earlier transfer or a conflicting borrow. Choose a correction that preserves the intended behavior.

| Diagnostic | Example | What to check |
| --- | --- | --- |
| `CV-TYPE-MISMATCH` | `let value: i32 = "x";` | For text, write `let value = "x";`. For a number, supply an integer or [parse the input](../standard/values.md) and handle failure |
| `CV-WRITE-REQUIRED` | Calling `push` on a vector bound by `let` | Use `var` if this local should change. Check the parameter contract if the caller owns it |
| `CV-BORROW-CONFLICT` | `s.append_format(f"{s}")` | The formatter still needs the contents of `s`. Save an independent copy first if the old contents are needed |
| `CV-LINT-EXPRESSION-BODY` | A function body with a single return | Preview the suggested expression body with `carven fix --dry-run FILE` |

`check` tests source validity. `lint` also reports simplifications. A warning can accompany a successful check. `fix FILE` applies verified edits. Review the diff and run the affected tests.

To locate a parsing issue, inspect `carven dump tokens FILE` and then `carven dump ast FILE`. For an execution problem, `carven interpret --trace FILE` writes executed statements, calls and returns to standard error. Use `--max-steps N` to bound interpreter steps. For native build failures check the first failing stage, including C++ declarations and linked definitions after Carven analysis succeeds.

## Read a JSON report

Inspect the exit status and read `schema_version`, `status`, `diagnostics` and `static_output`. Invalid command arguments can fail before a report exists.

- Match diagnostics by `code`, `severity` and the relevant source location. The message can vary with the source. Where present, `range.start` and `range.end` are zero-based UTF-8 byte offsets in `path`, with the end excluded. Use the exact source snapshot that produced the report.
- A lint finding can include `edits`. Each edit contains a `span` and a `replacement`. Use `fix --dry-run` to see the complete proposed source.
- `static_output` contains output from static execution, with `stream` and `text` for each chunk. A print inside a `const` block can produce output during a check.

## Format source files

| Invocation | Effect |
| --- | --- |
| `carven format FILE` or `carven format -` | Write the formatted file or standard input to stdout |
| `carven format check [paths...]` | Report files that need formatting without writing |
| `carven format write [paths...]` | Rewrite the selected files |
| `carven format [directory]` | Recursively format in place, starting in the current directory if omitted |

Directory scans honor `.gitignore` files within the scan and skip hidden directories and symbolic links. Explicit files bypass ignore rules. Use `-j 1` for sequential processing. `format check` exits with 0 for formatted input, 1 when changes are needed, and 2 if processing fails. Use `carven format check -` for standard input.

## Format values in a program

Use [string interpolation](../language/text.md) to construct an owned `String`. Double the braces to print literal braces. A colon introduces a format specification. Nested expressions supply width and precision.

```carven run
const id = 42;
const title = f"job-{id:04}";
let width = 6;
let precision = 2;
let value = 12.5;
var line = f"{{{title}}}";
line.append_format(f" {value:{width}.{precision}f}");
println(line);
println(f"{id:08x}");
```

```text
{job-0042}  12.50
0000002a
```

`04` pads a decimal integer to four digits. `08x` selects lowercase hexadecimal with zero padding. The floating value occupies six columns, including a leading space, with two fractional digits. Use nonnegative integers for dynamic width and precision. In a `const` initializer the formatter must handle the entire expression during static execution.

Each expression inside the braces runs once, in source order, before formatting starts. Scalar values are saved when read. A `String` argument retains access to its contents until formatting. If an expression fails, later expressions are skipped and completed effects remain.

`append_format` requires a writable `String` and a direct interpolation expression. Finish reading views of the destination before appending. A computed scalar such as `line.byte_length()` can appear in a hole. For an existing string use `line.append(text)`.

## Print a value

`println("{value}", 3)` prints `{value} 3`. A plain string is literal. The [print functions](../standard/io.md) separate arguments with one space. `println` and `eprintln` also accept zero arguments to emit a newline.

```carven run
struct Item { id: i32, name: str }
println(Item { id: 7, name: "sky" });
```

```text
Item {
    id: 7,
    name: "sky",
}
```

Structural display quotes nested text and abbreviates large values with `...`. Its limits are eight levels of expansion, 64 elements per sequence and 16,384 UTF-8 bytes. For data exchange, use a [serializer](../standard/data.md).
