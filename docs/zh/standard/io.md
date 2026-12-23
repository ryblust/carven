# 流、文件与进程

[标准库](README.md) · [std::io](../../standard/api/io.md) · [std::fs](../../standard/api/fs.md) · [std::process](../../standard/api/process.md) · [English](../../standard/io.md)

## 选择文本或字节

一般输出用 `print` 或 `println`，错误信息用 `eprint` 或 `eprintln`。名字以 `ln` 结尾的函数会在末尾换行。这四个函数都可以直接使用。

如果调用方需要处理写入失败，用 `write_stdout(text)?` 原样写出并刷新文本，或用 `await write_stdout_async(&&bytes)?` 移交字节向量。两者失败时都报告 `StdoutError`。一次只能有一个异步写入操作。取消操作时，部分内容可能已经写出。

通过 [std::io.terminal](../../standard/api/io.terminal.md) 可以查看终端列数，判断标准错误是否连接到终端，以及终端是否支持 ANSI 转义序列。

从 `std::io` 导入 `stdin`。`stdin()` 返回标准输入句柄。用 `await` 等待每次读取，匹配 `.Data(value)` 和 `.End` 来区分空行与输入结束。

| 方法 | 结果 | 可恢复失败 |
| --- | --- | --- |
| `read(max_bytes)` | 一块字节或结束 | `StdinError` |
| `read_all(limit)` | 限额内的全部字节 | `StdinError`、`InputTooLarge` |
| `read_text(limit)` | UTF-8 文本 | 另有 `UTF8Error` |
| `with_line_limit(n).read_line()` | 去掉 LF 或 CRLF 的文本，或结束 | 同 `read_text` |

## 从字节流取出各行

对一个完整缓冲区使用 `ByteLines::new()`。每次 `next(bytes)` 返回 `.Line(start, end, terminated)` 或 `.End`。用这些偏移从同一输入切片，范围排除 LF，保留 CR。

```carven run
import std::io using LineFramer;

var framer = LineFramer::new(32, .Strip);
framer.feed("rea".bytes)?;
let records = framer.feed("dy\r\n".bytes)?;
println(str::from_utf8(records.first())?);
framer.finish(.Reject)?;
```

`LineFramer` 跨块组装记录。字节上限计入剥离前的 CR，排除 LF。`finish(.Return)` 返回末尾未换行的记录，`.Reject` 则报告 `Truncated`。超限时报告 `TooLong` 并结束组装，结束后再次调用会报告 `Finished`。取得完整记录后再解码。

## 文件

- `read_bytes(path)?` 和 `read_text(path)?` 读取整个文件。`FileError` 包含操作、路径与原因。非法文本的 UTF-8 错误保存在 `.InvalidUTF8` 中。
- 分块读取可用 `FileReader::open(path)?`，传入正的字节数上限，反复调用 `reader.read(limit)?` 直到 `.End`。`size()` 可能不可用或变化。显式调用 `close()?` 可接收关闭失败。
- 覆写用 `write_text` 或 `write_bytes`，原子替换用相应的 `_atomic` 入口，只新建用 `write_text_new`。检查仅创建操作返回的布尔值。
- `entries` 按序列出直接子项。`files` 通过 `DirectoryScan` 控制递归与排除路径。`link_status` 检查条目本身，对符号链接返回 `.Other`。`status` 跟随链接。路径拆分与组合用 `parent`、`filename` 和 `join`。

### 临时目录

用 `TemporaryDirectory::create()?` 为一次任务创建独立的工作目录。需要和目标文件位于同一文件系统时，用 `create_in(parent)?` 在已有父目录下创建。

```carven
import std::fs using { TemporaryDirectory, join, write_text }

let work = TemporaryDirectory::create()?;
write_text(join(work.path(), "result.txt"), "42")?;
work.close()?;
```

复制句柄会共享同一个目录。最后一个句柄释放时会尝试删除目录及其内容。需要处理清理错误时，像上例一样显式调用 `close()?`。要保留结果，改用 `keep()`。这两个操作对所有副本生效。不要在使用期间移动或替换目录。

## 进程

向 `run` 传入程序和参数列表。分别检查进程返回的退出码与 `ProcessError`。`run_with` 还可选择工作目录和输出文件。空路径表示继承对应的流。重定向路径以调用者目录为基准。

`Process::spawn` 打开管道。发送大量输入时同时读取输出，写完后调用 `close_input()?`，再等待 `wait()` 获得退出状态。`terminate` 请求终止。`spawn_inherited` 继承父进程的流。对多个独立命令，`ProcessGroup` 的 `wait` 报告已完成子进程的下标和状态。[std::process.jobs](../../standard/api/process.jobs.md) 负责解析并发数限制。

脚本通过 `main(args)` 接收 `--` 后的参数。`arguments()` 提供进程参数列表，其中可能包含解释命令和脚本路径。

### 收集子进程的输出

只需要结果时，用 `Process::capture`。下面的程序从 `PATH` 中查找 Carven，打印退出状态、标准输出的字节数和截断标记。

```carven
import std::process using { Process, ProcessError, find_executable }

private async fn main() throw ProcessError {
    let result = await Process::capture(find_executable("carven")?, ["--version"], "", 4096)?;
    println(result.status, result.stdout.length(), result.stdout_truncated);
}
```

第三个参数是工作目录，空字符串表示沿用当前目录。子进程读到的标准输入为空。标准输出和标准错误分别保留前 4096 字节，超出部分继续读取并丢弃。先检查 `stdout_truncated` 和 `stderr_truncated`，再按需解码。字节上限可能截断一个 UTF-8 字符。退出码非零仍会返回结果。

要把完整输出写入文件，用 `Process::spawn_with(program, args, options)?`。路径规则和 `run_with` 相同。可以继续做其他工作，再用 `await child.wait()?` 等待结束。给 `wait()` 设置超时只会取消等待，调用者仍持有子进程，必要时调用 `terminate()?` 后再次等待。
