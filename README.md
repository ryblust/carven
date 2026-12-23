# Carven

[简体中文](README.zh-CN.md) · [Learn](docs/learn/README.md) · [Documentation](docs/README.md) · [Examples](examples/README.md) · [Roadmap](docs/development/roadmap.md)

Carven is a language for scripts, native programs and libraries that work
with C++. You can run a source file in the interpreter, then compile it
to C++ for a native build. Carven's own compiler and build scripts use
the same language.

Two ideas shape how you write Carven.

**The call site shows who can do what.** Pass `text` to let a function
read a string, `&text` to let it modify the string, or `&&text` to give
it ownership. The variable's type stays `String`. In `read_text(path)?`,
the `?` tells you the caller propagates a read failure.

**Metaprogramming is still programming.** The same function can process a
string at compile time or at run time. A library can use ordinary loops
and conditions to inspect the fields of a type and decide how to encode
each one. See the [design principles](docs/development/principles.md).

## Install

Download the [Carven 0.2.0 toolchain](https://github.com/ryblust/carven/releases)
for your platform. Extract the complete archive into an empty directory,
add its `bin` directory to your `PATH` and check that `carven --version`
prints `carven 0.2.0`.

See [installation and VS Code setup](docs/toolchain/install.md) for platform
requirements. To build the compiler from source, follow the
[bootstrap guide](docs/development/README.md).

## Run a program

Save this as `hello.cv` in an empty directory. Open a terminal there.

```carven run
import std::ascii using is_digit;

const fn digits(text: str) -> String {
    var result = String {};
    for ch in text.chars {
        if is_digit(ch) => result.push(ch);
    }
    return result;
}

const code = digits("B4-2");
println(code);
```

The first command interprets the file. The second builds and runs a native
program. Each prints `42`.

```sh
carven interpret hello.cv
carven run hello.cv
```

The loop collects the ASCII digits in `B4-2`. The `const fn` declaration
allows compile-time calls. The `const code` binding requires one. Change
it to `let code` to run the same loop at run time.

Continue with [your first program](docs/learn/first-program.md) or try
[classifying characters at compile time](docs/learn/tokens.md).

## Start a project

```sh
carven init hello
cd hello
carven run
```

The new project prints `Hello, Carven!`. Replace `src/main.cv` with the
contents of `hello.cv` above and run `carven run` again to print `42`.
The [build script](docs/toolchain/projects.md) names the entry file.
Imports bring in the other modules.

| Goal | Start here |
| --- | --- |
| Learn by changing small programs | [Guided lessons](docs/learn/README.md) |
| Read, modify or transfer a value | [Language reference](docs/language/README.md) |
| Work with text, collections and files | [Standard library](docs/standard/README.md) · [Core API](docs/standard/api/core.md) |
| Check, test or inspect a project | [Command line](docs/toolchain/cli.md) |
| Call C++, embed Carven or replace running logic | [Interop](docs/interop/README.md) · [Hosting](docs/interop/hosting.md) |
| Use CMake or Xmake | [External builds](tests/integration/README.md) |
| Contribute | [Compiler](docs/compiler/README.md) · [Development](docs/development/README.md) · [Website](website/README.md) |

Carven is distributed under the [MIT license](LICENSE).
