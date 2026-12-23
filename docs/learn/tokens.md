# Classify characters at compile time

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/tokens.md)

Turn `a = 1` into three tokens by classifying each character at compile time. Skip spaces, treat ASCII digits as literals and the equals sign as punctuation, and count any other character as an identifier. These rules are specific to the exercise. [Carven identifiers](../language/lexical.md) use ASCII.

Save this program as `tokens.cv`. With Carven installed, run
`carven interpret tokens.cv` from the same directory.

```carven run
import std::ascii using is_digit;

private enum TokenKind {
    Identifier,
    Punctuation,
    Literal,
}

private const fn tokenize(source: str) -> Vector<TokenKind> {
    var tokens = Vector<TokenKind>::with_capacity(source.byte_length());
    for ch in source.chars {
        if ch == ' ' => continue;
        tokens.push(
            match ch {
                '=' => .Punctuation,
                _ if is_digit(ch) => .Literal,
                _ => .Identifier,
            }
        );
    }
    return tokens;
}

private const tokens = tokenize("a = 1");
println(tokens);
```

The program prints the tokens in input order.

```text
[
    TokenKind::Identifier,
    TokenKind::Punctuation,
    TokenKind::Literal,
]
```

## Why are there three tokens for five bytes?

Inside `tokenize`, type `source.` to see the editor’s suggestions. The method `byte_length()` counts UTF-8 bytes. The property `chars` lets the loop visit each Unicode scalar value. The loop skips two spaces and calls `push` three times.

Each character uses at least one byte, so the byte count is an upper bound on the number of tokens. The call to `with_capacity` reserves this much space in an empty vector. Each `push` adds one token.

## Try a different input

In the input string, replace `a` with `温`. The input now occupies seven
bytes. It still produces the same three tokens. Try replacing `1` with `12`
and predict the result.

The `const fn` declaration allows static evaluation. The `const tokens`
binding requests it for this input. Restore the original
input and replace `private const tokens` with `let tokens` to call the same
function at run time. The printed result stays the same.

[All lessons](README.md) · Next [Async workflows](async.md)
