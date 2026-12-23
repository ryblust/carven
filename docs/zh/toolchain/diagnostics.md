# 诊断与格式化

[文档](../README.md) · [本节目录](README.md) · [English](../../toolchain/diagnostics.md)

先用 `carven check` 找出错误，再用 `lint` 查看改进建议。想知道自动修复会改哪些地方，可以用 `fix --dry-run` 预览。在 `carven init` 创建的工程中试试下面的命令。只有最后一条会改写源文件。

```sh
carven check --json src/main.cv
carven lint --json src/main.cv
carven fix --dry-run src/main.cv
carven format src/main.cv
carven format check src
carven format write src/main.cv
```

## 读懂诊断

先看报告指向的文件和高亮表达式，再根据关联位置找到声明、此前的移交或冲突的借用。根据程序原意选择改法。

| 诊断码 | 例子 | 检查方法 |
| --- | --- | --- |
| `CV-TYPE-MISMATCH` | `let value: i32 = "x";` | 要保留文本就写 `let value = "x";`。要保存数字就提供整数或[解析输入](../standard/values.md)并处理失败 |
| `CV-WRITE-REQUIRED` | 对 `let` 绑定的向量调用 `push` | 若确实要修改这个局部变量，用 `var`。若所有者在调用方，检查形参的访问约定 |
| `CV-BORROW-CONFLICT` | `s.append_format(f"{s}")` | 格式化操作仍需读取 `s` 的内容。如果需要原内容，先保存独立的副本 |
| `CV-LINT-EXPRESSION-BODY` | 函数体中只有一条返回语句 | 用 `carven fix --dry-run FILE` 预览建议的表达式函数体 |

`check` 检查源码是否合法。`lint` 还会建议简化写法。检查成功时也可能有警告。`fix FILE` 应用已验证的修改。检查差异后运行相关测试。

定位语法问题时，先用 `carven dump tokens FILE` 检查词法单元，再用 `carven dump ast FILE` 查看语法树。排查执行问题时，`carven interpret --trace FILE` 会把执行的语句、调用和返回写到标准错误。可用 `--max-steps N` 限制解释步数。原生构建失败时先定位最早失败的阶段。Carven 分析通过后还需检查 C++ 声明与参与链接的定义。

## 读取 JSON 报告

先检查退出状态，再读取 `schema_version`、`status`、`diagnostics` 和 `static_output`。命令参数错误可能在产生报告前就结束进程。

- 根据 `code`、`severity` 和相关源码位置识别问题。提示文字随上下文变化。提供范围时，`range.start` 和 `range.end` 表示 `path` 所指文件中从零开始的 UTF-8 字节偏移，范围不含终点。按生成该报告时的源码内容解释位置。
- lint 建议可带有 `edits`。每项包含 `span` 和 `replacement`。用 `fix --dry-run` 查看修改后的完整源码。
- `static_output` 包含静态执行期间的输出，每块都有 `stream` 和 `text`。`const` 块中的打印操作可以在检查期间产生输出。

## 排版源文件

| 命令 | 效果 |
| --- | --- |
| `carven format FILE` 或 `carven format -` | 将文件或标准输入的排版结果写到标准输出 |
| `carven format check [路径...]` | 列出需要排版的文件，保留原文 |
| `carven format write [路径...]` | 写回选中的文件 |
| `carven format [目录]` | 递归排版并写回，省略目录时从当前目录开始 |

扫描目录时遵循扫描范围内的 `.gitignore`，跳过隐藏目录和符号链接。显式指定的文件不受忽略规则影响。用 `-j 1` 依次处理文件。`format check` 在无需修改时返回 0，需要修改时返回 1，处理失败时返回 2。检查标准输入用 `carven format check -`。

## 在程序中格式化值

使用[字符串插值](../language/text.md)构造拥有文本的 `String`。双写花括号可输出花括号本身。冒号后是格式说明，嵌套表达式提供宽度和精度。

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

`04` 把十进制整数补零至四位。`08x` 使用小写十六进制并补零至八位。浮点数占六列，含一个前导空格，保留两位小数。动态宽度和精度使用非负整数。`const` 初始化器中的格式化表达式必须能在静态执行期间完整求值。

格式化开始前，花括号里的表达式按源码顺序各求值一次。标量在读取时保存值，`String` 实参保留对内容的访问直到格式化。若表达式失败，后续表达式会跳过，已发生的效果保留。

`append_format` 需要可写的 `String` 和直接的插值表达式。追加前先结束对目标内容视图的读取。`line.byte_length()` 这样的标量结果可用于插值。追加已有文本用 `line.append(text)`。

## 打印值

`println("{value}", 3)` 输出 `{value} 3`。普通字符串按原文输出。[打印函数](../standard/io.md) 在参数之间加一个空格。`println` 和 `eprintln` 还可以不传参数，单独输出换行。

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

结构化显示会给嵌套文本加引号，用 `...` 省略过大的值。展开深度上限为八层，每个序列最多显示 64 项，最多保留 16,384 个 UTF-8 字节。交换数据时可使用[序列化接口](../standard/data.md)。
