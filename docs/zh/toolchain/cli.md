# 命令行

[文档](../README.md) · [本节目录](README.md) · [English](../../toolchain/cli.md)

用 `carven --version` 查看工具链版本，用 `carven help 命令名` 查看选项。下列方括号表示可选参数。程序参数写在 `--` 后。

## 工程与程序

```text
carven init <directory>
carven build [options] [target]
carven run [options] [target | file.cv] [-- args...]
carven test [options] [name | file.cv]
carven query [options] [script.cv]
carven clean [options]
```

| 命令 | 选择方式和结果 |
| --- | --- |
| `init` | 创建包含 `build.cv` 和 `src/main.cv` 的目录。用 `.` 表示当前目录 |
| `build` | 默认构建启用的目标，也可以指定目标名或用 `-g NAME` 选择一组产品 |
| `run` | 构建并启动工程中的可执行目标或独立文件。单文件默认使用 Debug |
| `test` | 按名称或 `-g NAME` 运行内联测试和独立测试。传入源文件时使用解释器运行测试 |
| `query` | 以 JSON 输出生效的计划。默认读取 `build.cv`。用 `--sources` 列出工程源码和导入，用 `--dependencies` 列出观察到的文件系统输入，失败时也保留 |
| `clean` | 清理登记的构建产物和单文件缓存。可限定配置，默认清理两种配置 |

用 `--debug` 或 `--release` 选择配置。工程构建、运行和测试可以用 `-j N` 或 `--jobs N` 指定并发任务上限，参数为正整数。`-g` 的完整写法是 `--group`。并发选项仅适用于工程目标。

`carven test file.cv` 支持 `--trace` 和 `--max-steps N`。它先执行文件中的[静态测试](../language/entry-testing.md)，再由解释器执行运行时测试。导入其他 Craft 时，编译器仍会初始化依赖模块中的程序常量，但不会因此选中该 Craft 的测试。

## 处理源文件

```text
carven check [--json] file.cv
carven lint [--json] file.cv
carven fix [--dry-run] file.cv
carven interpret [--trace] [--max-steps N] file.cv [-- args...]
carven compile [-o DIR] [--no-entry | --tests] roots...
carven dump [tokens | ast] file.cv
```

- `check` 分析文件及其导入，执行必要的静态求值。库文件无需程序入口。要执行测试（包括 `const test`），使用 `test` 命令。
- `lint` 提供建议。`fix --dry-run` 打印验证后的源码，`fix` 将结果写回文件。详见[诊断](diagnostics.md)。
- `interpret` 执行顶层语句或显式入口。`--trace` 将运行时执行的语句、调用和返回写到标准错误流，程序也可以写入同一条流。调用外部 C++ 函数需要解释器宿主提供相应绑定。
- `compile` 将所有根文件一起转译到[输出目录](artifacts.md)。`-o` 也可写为 `--output`。只预览而不写文件时，省略 `-o`，用 `--stdout` 查看指定模块，用 `--stdout=all` 查看全部生成代码。`--reachability` 需要显式输出目录，会跳过产品复用并写出 `carven/reachability.json`。
- `dump` 依次输出词法单元的种类、字节范围和原文，再输出语法树。指定 `tokens` 或 `ast` 可单独查看。

解释器默认不限制运行时步数。`--max-steps N` 设置非负的步数上限，嵌套调用共享这一上限。设为零时一步也不能执行。每项运行时测试单独计步。这个选项不改变编译期限制，也不限制输入或等待的实际用时。

上述源码命令和 `build`、`run`、`test`、`query`、`clean` 都可以加 `--timings`，各阶段耗时写到标准错误流。嵌套阶段可能重叠，比较总耗时请读汇总行。

[格式化源码](diagnostics.md)用 `carven format`。[浏览工程](inspect.md)用 `search`、`inspect` 和 `rename`。

## 离线查阅

在任意目录运行 `carven doc`，后接模块名、声明名或诊断码。命令读取同一套工具链中的标准库，无需打开工程或执行构建脚本。

```sh
carven doc std::meta
carven doc Vector
carven doc Vector.push
carven doc Vector::with_capacity
carven doc std::fs::read_text
carven doc CV-BORROW-CONFLICT
```

用 `Vector.push` 查询在向量上调用的方法。签名中的 `&self` 表示向量必须可写。传给 `push` 的值可以供它读取，也可以移交给它。用 `Vector::with_capacity` 查询在类型上调用的关联函数。

如果声明有说明，命令会一并显示。遇到重名时，可以从列出的限定名中选一个再查。只记得名字的一部分时，用 [search](inspect.md) 搜索。
