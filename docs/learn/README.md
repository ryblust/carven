# Learn Carven

Build a small program, change one input at a time and check the result. Start with [your first program](first-program.md).

Open a terminal in an empty directory. Unless a lesson says otherwise, replace the contents of `main.cv` with each complete example.

| Task | Command |
| --- | --- |
| Run the program | `carven interpret main.cv` |
| Check the code without running the program | `carven check main.cv` |
| Run the tests in the file | `carven test main.cv` |

## Make a small program

Calculate an order total and decide when to charge for delivery.

1. [Run your first program](first-program.md)
2. [Name and update values](values.md)
3. [Branches and loops](control.md)
4. [Calculations with functions](functions.md)

## Organize the data

Group related values, pass them to functions and format the result.

5. [Records and collections](aggregates.md)
6. [Read, update, and transfer values](ownership.md)
7. [Own text and borrow sequences](text.md)
8. [Format and print results](formatting.md)

## Split and verify a program

Organize code, recover from bad input and test a function in isolation.

9. [Split a program into modules](modules.md)
10. [Handling failures](failures.md)
11. [Capture state and pass behavior](closures.md)
12. [Test success and failure paths](testing.md)

## Choose when work runs

Compute route names at compile time, inspect fields and run several tasks together.

13. [Compile-time preparation](constants.md)
14. [Classify characters at compile time](tokens.md)
15. [Async workflows](async.md)

## Connect to native code

Use the native compiler on your computer to call a C++ function and make a Carven function available to C++.

16. [Call C++ and export an interface](interop.md)
17. [Use native pointers](pointers.md)

## Build a project

Start with inventory or JSON input for a single-file exercise. To work with multiple files, start with the shop project and use it in the next lesson.

18. [Process inventory requests](project.md)
19. [Read a JSON stream](data-pipeline.md)
20. [Build and test with Carven](build.md)
21. [Run, format, and diagnose](workflow.md)
22. [Follow a language server edit](lsp.md)

## Look up a rule

[Language](../language/README.md) · [Standard library](../standard/README.md) · [Toolchain](../toolchain/README.md) · [C++ interop](../interop/README.md) · [Example projects](../../examples/README.md) · [中文](../zh/learn/README.md)
