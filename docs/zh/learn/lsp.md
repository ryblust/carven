# 追踪语言服务器中的编辑

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/lsp.md)

改正一处错误后，旧的诊断消息可能还在路上。跟踪编辑器发出的一次修改，看看语言服务器怎样防止旧错误再次出现。

## 替换文件的全部内容

先从一个已打开的文件开始。这个例子里，每次修改都会传入完整的新文本和版本号。只有版本更新、必填字段都有效，程序才会替换原文。

```carven run
import std::json using { JSONParseError, JSONValue, JSONValueError }

struct Document {
    version: i64,
    text: String,
}

private fn apply(&doc: Document, params: JSONValue) throw JSONValueError {
    let version = params.get("textDocument")?.get_i64("version")?;
    if version <= doc.version => return;
    let text = params.get("contentChanges")?.at(0)?.get_string("text")?;
    doc = { version: version, text: &&text };
}

var doc = Document { version: 0, text: "" };
for input in [
    r#"{"textDocument":{"version":2},"contentChanges":[{"text":"let value = 42;"}]}"#,
    r#"{"textDocument":{"version":1},"contentChanges":[{"text":"old"}]}"#,
    r#"{"textDocument":{"version":3},"contentChanges":[{"text":7}]}"#,
] {
    try {
        apply(&doc, JSONValue::parse(input)?)?;
    } catch {
        JSONParseError(_) => println("Invalid JSON"),
        JSONValueError(_) => println("Invalid fields"),
    }
}
println(doc.version, doc.text);
```

第一条消息把版本更新为 2。接着收到的版本 1 已经过期，程序会忽略它。版本 3 的文本字段里却是数字 `7`，所以程序打印 `Invalid fields`，保留版本 2。下一行输出是 `2 let value = 42;`。把 `7` 改成 `"7"`，猜猜这次会输出什么。

## 沿着语言服务器追踪一次编辑

1. [读取输入](../../../tools/lsp/main.cv)。`read_input` 通过通道发送字节，分析和输出各有自己的任务。

2. [应用更改](../../../tools/lsp/protocol.cv)。`apply_changes` 按顺序构造新文本。后面的编辑范围针对前面编辑后的结果。

3. [调度分析](../../../tools/lsp/worker.cv)。`supervise` 管理分析器进程。服务器等待结果时仍然可以接收消息。

4. [验证结果是否有效](../../../tools/lsp/server.cv)。`finish_diagnostics` 丢弃取消任务和较早快照的结果。为当前版本[发布诊断](../../../tools/lsp/diagnostics.cv)，空列表会清除之前的错误。

5. 在 `main.cv` 中跟踪关闭流程。关闭读取任务和通道后，等候排队的输出写完。

## 检查过期结果是否被丢弃

在启用 Carven 扩展的编辑器中打开文件。输入 `let value: i32 = true;`，等待错误提示。把 `true` 改成 `42`，诊断应该消失。现在快速切换两个版本，最后保留 `42`。检查迟到的回复会不会让旧错误重新出现。

[全部课程](README.md)
