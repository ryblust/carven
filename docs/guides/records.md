# Recover from malformed records

Add up a batch of measurements and skip just the entries that cannot be read as integers.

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

The program prints `Skipped ?` and then `42`. When the parser reports `NumberParseError`, the handler prints the rejected field. Because the `try` block is inside the loop, the program can still add 30 to the total. What would happen if the `try` block surrounded the entire loop?

To continue after a malformed record in a stream, you also need to find the start of the next record. The [log analyzer](../../examples/log_analyzer/main.cv) separates the input into lines before processing each one. See [handling failures](../learn/failures.md).