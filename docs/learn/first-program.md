# Run your first program

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/learn/first-program.md)

Calculate the total for three items that cost 1,200 cents each. You’ll run the same program with the interpreter and as a native executable.

[Install Carven](../toolchain/install.md) and open a terminal in an empty directory. Run this command to check the installation. It should print `carven 0.2.0`.

```sh
carven --version
```

## Write and run a file

Save this code as `main.cv`. The first two lines use `let` to name the unit price and quantity. The last line multiplies them with `*` and prints the total. Each statement ends with a semicolon.

```carven run
let unit_price = 1200;
let quantity = 3;
println("Order total:", unit_price * quantity);
```

```sh
carven interpret main.cv
```

The program prints `Order total: 3600`. Change `quantity` from `3` to `4`, save the file and run the same command again. You should see `Order total: 4800`.

## Check the program and see the C++

```sh
carven check main.cv
carven compile --stdout main.cv
carven run main.cv
```

The first command checks the file. For this program, a successful check produces no output. The second command shows the C++ that Carven generates. The last command builds and runs the native program. It prints `Order total: 4800`.

Remove the last semicolon and run `carven check main.cv`. Find the location in the message, restore the semicolon, and check again.

## Start the program in main

So far, the program has run the statements at the top level of the file. You can also put those statements in a function named `main`. Replace the contents of `main.cv` with this version and run `carven interpret main.cv`.

```carven run
fn main() {
    let unit_price = 1200;
    let quantity = 3;
    println("Order total:", unit_price * quantity);
}
```

This version sets `quantity` back to 3, so it prints `Order total: 3600`.

Choose one entry point per program. A file that contains only `const price = 1200;` passes `carven check` but has no entry point. To run it, add a statement such as `println(price);` or define `main`.

[All lessons](README.md) · Next [Name and update values](values.md)
