# Own text and borrow sequences

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/text.md)

Build a message, save a copy and borrow a view of the original. See what happens to each when you edit the message.

## Build a message

```carven run
var title: String = "Carven";
title.append(" language");
let snapshot = title;
title.push('!');

println(snapshot);
println(title);
```

A `String` owns its text. Use `append` for a string and `push` for a single character. Only the second line ends in `!` because the first line comes from a copy. A `str` view borrows the original text.

Try raw text for paths, a hash delimiter around embedded quotes, and triple quotes for multiple lines. Compare the indentation in the output.

```carven run
let path = r"C:\tools\bin\";
let quoted = r#"{"name": "{name}"}"#;
let message = """
    Hello
      Carven
    World
""";

println(path);
println(quoted);
println(message);
```

## Keep the source valid

Save this example as `main.cv` and run `carven check main.cv`. The compiler rejects the call to `append` because the next line still needs the borrowed text.

```carven
var text: String = "hello";
let view = text.as_str();
text.append("!");
println(view);
```

To append the original text to itself, keep a copy. The output is `hellohello`.

```carven run
var text: String = "hello";
let copy = text;
text.append(copy);
println(text);
```

## Count bytes or visit characters

```carven run
let text = "A我";
println(text.byte_length());

for scalar in text.chars {
    println(scalar);
}

let bytes = text.bytes;
for index in 0..text.byte_length() {
    println(index, bytes[index]);
}
```

`A我` has four UTF-8 bytes but two Unicode scalar values. `.chars` visits the two scalars. To inspect byte 1, index `bytes[1]`. It holds 230, the first byte of `我`.

## Borrow a range of elements

```carven run
fn sum(values: [i32]) -> i32 {
    var result = 0;

    for value in values {
        result += value;
    }

    return result;
}

let values = [2, 4, 6];
let middle = values.slice(1, 3);
println(sum(values), sum(middle));
```

A parameter of type `[i32]` accepts a slice. Here `slice(1, 3)` borrows the elements at indices 1 and 2, so the program prints `12 10`. Keep the original collection alive while using the slice.

## Split a report into lines

```carven run
import std::utf using lines;

let result = lines("alpha\n\ngamma\n");
println(result.length(), result[0], result[2]);
println(result[1].is_empty());
```

Each line returned by `lines` owns its text. The blank line in the middle counts as a line. The newline after `gamma` ends that line without adding another one. Remove the final newline and check the output.

[All lessons](README.md) · Next [Format and print results](formatting.md)
