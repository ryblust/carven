# Read a JSON stream

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/data-pipeline.md)

Read one JSON object per line and add up the valid amounts. Accept only integers from 0 through 1,000,000. Send the summary to standard output and the reason for each rejection to standard error.

Save the program as `ledger.cv`.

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

## Prepare the input

Create `input.ndjson` with these three lines.

```text
{"amount":1250}
{"amount":-1}
{"amount":750}
```

In a shell that supports `<` for input redirection, run the commands below. In PowerShell, replace the second command with `Get-Content input.ndjson | carven interpret ledger.cv` for this ASCII input.

```sh
carven test ledger.cv
carven interpret ledger.cv < input.ndjson
```

The first command runs both static tests without reading the file. The second reports `Amount outside policy: -1` and prints `{"count":2,"total":2000}`.

## Decide when to continue

Try inserting a blank line between two valid records. The program tries to parse it and continues after reporting the error. Only `.End` signals the end of input.

Compare three inputs, `{`, `{}` and `{"amount":-1}`. Each reaches a different `catch` branch. The program keeps the previous total in all three cases. Before adding a valid amount, `assert` checks that the sum will fit in an `i64`.

A stream error, a line longer than 4,096 bytes of content or invalid UTF-8 makes `main` report a failure. A line that exceeds the limit stays in the buffer. Retrying with the same limit encounters the same line. Finally, try an input file without a newline after the last record.

[All lessons](README.md) · Next [Build and test with Carven](build.md)
