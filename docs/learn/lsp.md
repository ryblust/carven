# Follow a language server edit

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/lsp.md)

Follow a change from the editor to the language server and see how the server keeps an old error from reappearing after you fix it.

## Replace the text of a file

Start with a single open file. In this example each edit replaces the entire file and includes a version number. Accept the edit only if it has a newer version and all required fields are valid.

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

The first message sets the version to 2. The program ignores version 1 because it arrives later. Version 3 contains the number `7` where the program expects text. The program prints `Invalid fields` and keeps version 2, so the next line is `2 let value = 42;`. Change `7` to `"7"` and predict the output.

## Follow an edit through the language server

1. [Read input](../../tools/lsp/main.cv). `read_input` sends bytes through a channel while analysis and output have their own tasks.

2. [Apply changes](../../tools/lsp/protocol.cv). `apply_changes` builds the next text in order. A range in a later edit refers to the result of earlier edits.

3. [Schedule analysis](../../tools/lsp/worker.cv). `supervise` manages an analyzer process. The server can continue to read messages while waiting.

4. [Check freshness](../../tools/lsp/server.cv). `finish_diagnostics` discards cancelled work and results from older snapshots. [Publish diagnostics](../../tools/lsp/diagnostics.cv) for the current version. An empty list clears earlier errors.

5. Follow shutdown in `main.cv`. Close the reader and channels, then wait for queued output to drain.

## Check that stale results are discarded

Open a file with the Carven editor extension. Type `let value: i32 = true;` and wait for the error. Replace `true` with `42`. The diagnostic should disappear. Now alternate the two versions quickly and finish with `42`. Check that a delayed reply cannot restore the old error.

[All lessons](README.md)
