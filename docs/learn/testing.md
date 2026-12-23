# Test success and failure paths

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/testing.md)

Check the total for an order, then test what happens when a function rejects its input. You can run these tests without defining `main`.

## Check a successful result

Save this as `totals.cv`. A test can sit next to a function in the same module and call private helpers.

```carven
fn total(price: i32, count: i32) -> i32 => price * count;

test "line total" {
    check(total(12, 3) == 36);
    check(total(12, 0) == 0, "zero quantity");
}

test {
    check(total(0, 5) == 0);
}
```

```sh
carven test totals.cv
```

The interpreter runs both tests. The report shows `0 static` and `2 runtime`. To try a compile-time test, change `fn total` to `const fn total` and the first `test` to `const test`. Run the same command again. You should see `1 static` and `1 runtime`.

Change `36` to `35` and read the location, failed expression and values. Restore the correct expectation.

Try `check(false && total(12, 3) == 35);`. The first operand decides the result. The report marks the skipped comparison as `<not evaluated>` because the function never ran.

## Protect a dependent operation

Replace the contents of `main.cv` with the following tests and run `carven test main.cv`. The first test deliberately uses an empty vector.

```carven
test "first sample" {
    let samples: Vector<i32> = [];
    require(!samples.is_empty(), "need at least one sample");

    check(samples[0] == 7);
    println("sample checked");
}

test "next case" {
    println("next test");
}
```

If `check` fails, the test records the failure and continues. Here, continuing would access an element that doesn’t exist. The failed `require` stops the first test before it reads `samples[0]`. The second test still runs. Use `fail` when reaching a particular branch already means the test has failed.

## Verify a failure value

```carven
struct Invalid {
    value: i32,
}

fn positive(value: i32) -> i32 throw Invalid {
    if value <= 0 => throw Invalid { value };

    return value;
}

test "reject zero" {
    let rejected = try {
        positive(0)?;
        -1
    } catch {
        Invalid(error) => error.value,
    };

    check(rejected == 0);
}
```

Run `carven test main.cv`. The handler extracts the rejected input, and `check` verifies that it was 0. Replace `positive(0)` with `positive(1)`. The call now succeeds and the test fails because `rejected` is −1. A test must handle every failure that could escape it.

## Distinguish an invariant from a test expectation

```carven
fn bounds(values: [i32]) -> (i32, i32) {
    assert(!values.is_empty(), "bounds needs at least one sample");
    var (lower, upper) = (values[0], values[0]);
    for value in values {
        if value < lower => lower = value;
        if value > upper => upper = value;
    }
    return (lower, upper);
}

test "mixed signs" {
    check(bounds([7, -2, 4]) == (-2, 7));
}

test "growing runtime batch" {
    var values: Vector<i32> = [7];
    values.push(-2);
    values.push(4);

    check(bounds(values) == (-2, 7));

    let removed = values.remove(1);
    check(removed == -2);
    check(bounds(values) == (4, 7));
}
```

The function `bounds` reads `values[0]`, so it requires at least one value. An `assert` checks that requirement on every call and stops execution if it fails. If empty input is a normal possibility, let the caller handle it. The tests check the bounds for a mix of positive and negative values, then for a vector as it grows and shrinks.

## Run native project tests

Use `carven test` from a directory containing `build.cv` to build and run the project’s tests. The [project lesson](build.md) creates a target with a test in an imported module.

[All lessons](README.md) · Next [Compile-time preparation](constants.md)
