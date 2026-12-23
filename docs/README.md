# Carven documentation

[中文](zh/README.md) · [Install Carven](toolchain/install.md) · [First program](learn/first-program.md)

Use Carven to run a script, build a native application or write a library for C++. Start with the short program below, or try one of the [example projects](guides/examples.md).

After you [install Carven](toolchain/install.md), save this program as `hello.cv`.

```carven run
const fn doubled(n: i32) -> i32 => n * 2;

const answer = doubled(21);
println(answer);
```

Open a terminal in the directory that contains `hello.cv`. Run `carven interpret hello.cv` to interpret the file. Then run `carven run hello.cv` to build and run a native program. Both commands print `42`.

## Write a program

| Guide | What you can do |
| --- | --- |
| [Tutorials](learn/README.md) | Run a small program, change it and check the result |
| [Language](language/README.md) | Look up syntax, types, ownership, static execution and failure contracts |
| [Standard library](standard/README.md) | Find operations, imports and examples for a task |
| [Tools](toolchain/README.md) | Set up the editor, build, inspect, test and format a project |
| [C++ interop](interop/README.md) | Import a function or use a generated API from C++ |
| [Hosting](interop/hosting.md) | Load and replace logic inside a running application |

## Work on Carven

[Compiler architecture](compiler/README.md) follows a source file through
analysis, interpretation and C++ generation. [Development](development/README.md)
covers self-hosting, testing and contributions. Consult the
[design principles](development/principles.md) when choosing an approach
and the [roadmap](development/roadmap.md) for open problems.
