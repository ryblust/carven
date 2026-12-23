# Run, format, and diagnose

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/workflow.md)

Find out why a test failed, format the file and trace a call in the interpreter. The last exercise uses the [shop project](build.md) to find every use of a function.

## Start from a single file

Save this as `prices.cv`.

```carven
const fn line_total(price: i32, quantity: i32) -> i32 => price * quantity;

const test {
    check(line_total(12, 3) == 36);
}
```

```sh
carven test --timings prices.cv
```

This runs one static test and reports stage timings. Change 36 to 35 and run the command again. The diagnostic shows the computed value 36. Restore the expectation, then remove `const` from the function and rerun the test. The static test needs a `const fn`. Restore `const` before continuing.

## Format one file

```sh
carven format prices.cv
carven format write prices.cv
carven format check prices.cv
```

Use `carven format prices.cv` to preview the changes in the terminal. The `write` command saves them to the file. The `check` command tells you whether the file still needs formatting. Run `carven format check .` to check the entire directory.

## Follow an execution

Save the `clamp_count` program from [branches and loops](control.md) as `main.cv`.

```sh
carven interpret --trace main.cv
carven interpret --max-steps 10000 main.cv
carven compile -o generated main.cv
```

Find both calls to `clamp_count` in the trace. The call with `-3` returns on line 2, and the call with `12` reaches line 3. The second command limits the interpreter’s work. The last writes C++ and a manifest to `generated`.

## Find the caller

Return to the [shop project](build.md).

```sh
carven inspect
carven search fn discounted --exact
carven inspect discounted --refs
```

The first command gives an overview of the project. The next two locate the definition of `discounted` and list its references. Can you find both the application call and the calls in the test? See the [toolchain guide](../toolchain/README.md) for command options.

[All lessons](README.md) · Next [Follow a language server edit](lsp.md)
