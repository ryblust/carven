# 找到符号及其调用者

[文档](../README.md) · [本节目录](README.md) · [English](../../toolchain/inspect.md)

只要知道函数名，就能找到它的定义，查看哪些地方调用了它，还能预览改名会影响哪些代码。运行 `carven init demo`，进入 `demo` 目录，把 `src/main.cv` 的内容替换为下面两行。保留示例中的换行，后面命令里的行号和列号才能对上。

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

1. 不带参数的 `inspect` 显示当前工程及其覆盖的源码。
2. 即使不知道文件名，也能用 `search` 列出匹配的声明。
3. `--at` 选中对 `twice` 的调用，`--refs` 列出已确认的引用。行、列从 1 开始，列按 Unicode 标量值计数。
4. `--operations` 显示直接调用实例中观察到的比较、默认构造和绑定复制。结果为空只说明这些类别没有匹配记录。实际耗时和分配次数需要另行测量。
5. `rename` 在 Debug 和 Release 两种配置中预览改名，文件保持原样。可选择内部函数、导入别名和字段。工程外的调用者、序列化字段名等字符串需要另行检查。

## 缩小范围

```sh
carven search type Vector --std --exact
carven inspect std::core::Vector --std
```

同一个短名称可能同时指向一个类型和一个枚举成员。可以用限定名查看，或按种类搜索。支持的种类有 `fn`、`method`、`field`、`struct`、`class`、`enum`、`case`、`const`、`test`、`module` 和 `type`。指定 `--kind KIND` 时，位置参数表示名称。用 `--` 引出字面名称。`--exact` 要求全名和大小写一致。

两个命令都支持 `--module NAME`、`--target NAME`、`--std`、可见性过滤 `--private`、`--bare`、`--export` 和 `--json`。判断符号还有没有调用者之前，先确认查询覆盖了哪些文件。
