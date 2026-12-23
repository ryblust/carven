# 从损坏的记录中恢复

把一批测量值加起来。如果某个值无法解析成整数，跳过这一项，继续处理后面的数据。

```carven run
import std::core using NumberParseError;

var total = 0;
for field in ["12", "?", "30"] {
    try {
        total += i32::parse(field)?;
    } catch {
        NumberParseError(_) => println("Skipped", field),
    }
}
println(total);
```

程序先打印 `Skipped ?`，再打印 `42`。解析器遇到 `?` 时会抛出 `NumberParseError`，`catch` 分支打印出错的字段。这里的 `try` 写在循环里面，所以程序还能继续累加 30。如果用 `try` 包住整个循环，结果会怎样？

在输入流中跳过一条错误记录，还得知道下一条记录从哪里开始。[日志分析器](../../../examples/log_analyzer/main.cv)先把输入按行分开，再逐条处理。更多例子见[失败处理与恢复](../learn/failures.md)。