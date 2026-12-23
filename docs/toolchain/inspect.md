# Find a symbol and its callers

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/toolchain/inspect.md)

If you know a function’s name, you can find its definition and check who calls it before you rename it. Create a project with `carven init demo`, enter `demo` and replace `src/main.cv` with the following two lines. Keep the line breaks so the positions in the commands match your file.

```carven run
private fn twice(n: i32) -> i32 => n * 2;
fn main() { println(twice(21)); }
```

```sh
carven inspect
carven search fn twice
carven inspect src/main.cv --at 2:21 --refs
carven inspect src/main.cv --at 2:21 --operations
carven rename src/main.cv --at 1:12 double_it --dry-run
```

1. `inspect` shows the active project and which sources it covers.
2. `search` lists matching declarations, even if you do not know the file.
3. `--at` selects the call to `twice`. `--refs` lists confirmed references.
   Lines and columns start at one. Columns count Unicode scalar values.
4. `--operations` shows comparisons, default construction and binding copies
   observed for a direct call instance. An empty result covers those categories
   only. It gives no timing or allocation count.
5. `rename` previews changes in Debug and Release without writing files.
   It handles internal functions, import aliases and fields. Review uses
   outside the project and strings such as serialized field names separately.

## Narrow the search

```sh
carven search type Vector --std --exact
carven inspect std::core::Vector --std
```

A short name can denote both a type and an enum case. Use a qualified name
for inspection or restrict the search to a kind. The supported kinds are
`fn`, `method`, `field`, `struct`, `class`, `enum`, `case`, `const`, `test`,
`module` and `type`. Use `--kind KIND` to treat the positional word as a name.
Use `--` before a literal name. `--exact` matches the complete case-sensitive name.

Both commands accept `--module NAME`, `--target NAME`, `--std`, the visibility
filters `--private`, `--bare` and `--export`, and `--json`. Inspect the
reported coverage before treating a missing reference as evidence of no use.
