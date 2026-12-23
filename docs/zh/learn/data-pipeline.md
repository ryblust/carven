# 读取 JSON 输入流

[文档](../README.md) · [本节目录](README.md) · [English](../../learn/data-pipeline.md)

逐行读取 JSON 对象，只把有效金额计入总额。金额必须是 0 到 1000000 之间的整数。程序把汇总结果写到标准输出，把每条记录被拒绝的原因写到标准错误流。

把程序保存为 `ledger.cv`。

```carven
import std::io using { stdin, StdinError, InputTooLarge }
import std::utf using UTF8Error;
import std::json using { JSONValue, JSONParseError, JSONValueError }

struct InvalidAmount {
    amount: i64,
}

const fn amount_of(text: str) -> i64 throw JSONParseError + JSONValueError + InvalidAmount {
    let record = JSONValue::parse(text)?;
    let amount = record.get("amount")?.as_i64()?;
    if amount < 0 || amount > 1000000 => throw InvalidAmount { amount };
    return amount;
}

const fn summary(count: usize, total: i64) -> String throw JSONValueError {
    var result = JSONValue::object();
    result.set("count", JSONValue::unsigned_integer(count as u64))?;
    result.set("total", JSONValue::integer(total))?;
    return result.to_json()?;
}

async fn main() throw StdinError + InputTooLarge + UTF8Error {
    let input = stdin().with_line_limit(4096);
    var accepted: usize = 0;
    var total: i64 = 0;

    while {
        match await input.read_line()? {
            .End => break,
            .Data(line) => {
                try {
                    let amount = amount_of(line)?;
                    assert(total <= 9223372036854775807i64 - amount, "ledger total overflow");
                    total += amount;
                    accepted += 1;
                } catch {
                    JSONParseError(error) => eprintln("Invalid JSON at byte", error.offset),
                    JSONValueError(_) => eprintln("Expected an object with an integer amount"),
                    InvalidAmount(error) => eprintln("Amount outside policy:", error.amount),
                }
            },
        }
    }

    try {
        println(summary(accepted, total)?);
    } catch {
        JSONValueError(_) => eprintln("Cannot create summary"),
    }
}

const test "valid amount" {
    let amount = try {
        amount_of(r#"{"amount":1250}"#)?
    } catch {
        _ => fail("valid record must succeed"),
    };

    check(amount == 1250);
}

const test "negative amount is a policy failure" {
    try {
        amount_of(r#"{"amount":-1}"#)?;
        fail("negative amount must fail");
    } catch {
        InvalidAmount(error) => check(error.amount == -1),
        _ => fail("expected InvalidAmount"),
    }
}
```

## 准备输入

创建 `input.ndjson`，填入下面三行。

```text
{"amount":1250}
{"amount":-1}
{"amount":750}
```

在支持用 `<` 重定向输入的命令行中运行以下命令。对于这份只含 ASCII 字符的输入，在 PowerShell 中可以把第二条命令换成 `Get-Content input.ndjson | carven interpret ledger.cv`。

```sh
carven test ledger.cv
carven interpret ledger.cv < input.ndjson
```

第一条命令执行两项静态测试，不读输入文件。第二条命令报告 `Amount outside policy: -1`，并打印 `{"count":2,"total":2000}`。

## 决定何时继续

在两条有效记录之间插入一个空行试试。程序也会尝试解析这一行，报错后继续往下读。只有 `.End` 表示输入结束。

再分别试试 `{`、`{}` 和 `{"amount":-1}`。它们会进入不同的 `catch` 分支，之前的总额都保持不变。每次累加有效金额前，`assert` 都会检查结果是否在 `i64` 的范围内。

如果读取出错、某行内容超过 4096 字节，或输入含有无效的 UTF-8，`main` 就会向外报告失败。超长的行仍然留在缓冲区里，用同样的长度限制重试，还会读到这一行。最后，试试删掉末条记录后的换行符。

[全部课程](README.md) · 下一课 [用 Carven 构建与测试](build.md)
