# Build and test with Carven

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/build.md)

Build a small shop application and run the tests for its pricing rule. Use the [installed toolchain](../toolchain/install.md) and its native compiler.

Create an empty directory named `shop` and a subdirectory named `src`. Run all commands in this lesson from `shop`.

## Put the calculation next to its test

Save the pricing rule and its test in `src/pricing.cv`. The price is in cents. A discount of 25 reduces the price by 25 percent. The function expects a percentage between 0 and 100.

```carven
fn discounted(price: i32, percent: i32) -> i32 =>
    price * (100 - percent) / 100;

test "discounted price" {
    check(discounted(1200, 0) == 1200);
    check(discounted(1200, 25) == 900);
}
```

In `src/main.cv`, import the function and print a discounted price.

```carven
import .pricing using discounted;

println("Order total:", discounted(1200, 25));
```

## Give the application a name

Save this as `build.cv` beside the `src` directory.

```carven
import std::build using project;

project({
    targets: [{
        name: "shop",
        kind: .Executable,
        sources: ["src/main.cv"],
        ...
    }],
    ...
})?;
```

The call to `project` defines a build plan. Each `...` fills the remaining fields with defaults, and `?` passes on any build failure. Only `src/main.cv` appears in `sources`. Its import leads Carven to `pricing.cv` and the test in that file.

```sh
carven build
carven run shop
carven test shop
carven query --sources
```

The application prints `Order total: 900`. The test checks the price with and without a discount. Look for both source files in the output of `carven query --sources`.

Change 900 to 901 in the test, run `carven test shop` again and restore the correct value. To run tests in a file the application never imports, add a [test target](../toolchain/projects.md) to the plan’s `tests` field.

## Compose settings

Run `carven run --release shop` and check that the optimized build also prints `Order total: 900`. Now use a function to select an optimization setting for this target. Replace `build.cv` with the following code.

```carven
import std::build using { project, BuildOptions }

fn options_for(compact: bool) -> BuildOptions => {
    settings: [.Optimize(if compact { .Size } else { .None })],
    ...
};

project({
    targets: [{
        name: "shop",
        kind: .Executable,
        sources: ["src/main.cv"],
        options: options_for(true),
        ...
    }],
    ...
})?;
```

Run `carven query` and find `optimization` under `native_settings` for `shop`. Change `options_for(true)` to `options_for(false)` and query again. The value changes from `Size` to `None`.

[All lessons](README.md) · Next [Run, format, and diagnose](workflow.md)
