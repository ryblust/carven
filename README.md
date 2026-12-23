# Carven

[简体中文](README.zh-CN.md) · [Learn](docs/learn/README.md) · [Documentation](docs/README.md) · [Examples](examples/README.md) · [Roadmap](docs/development/roadmap.md)

Carven is a higher-level language for writing native programs with the C++
libraries and tools you already use. Run a script as you edit it, then compile
the same source to C++. For rules that need to change while an application
is running, embed the Carven runtime in a C++ host. The host keeps the state
and can replace the rules.

Someone writing a first script should have access to the same tools as a
standard library author. In Carven you can tell from a call whether a function
may change the value you pass in. Once you know how to write a loop, you can
also ask the compiler to walk a type’s fields and generate code for each one.

## Update a player’s score

Give Ada two points, then print each field in her player record.
Save this program as `score.cv` in an empty directory.

```carven run
import std::meta using { meta, field }

struct Player {
    name: String,
    score: i32,
}

fn award(&player: Player, points: i32) {
    player.score += points;
}

fn show<T>(value: T) {
    const for member in meta<T>().fields {
        println(f"{member.name}: {field(value, member)}");
    }
}

var player = Player { name: "Ada", score: 40 };
award(&player, 2);
show(player);
```

After you [install Carven](#install), run the file first with the interpreter
and then as a native program.

```sh
carven interpret score.cv
carven run score.cv
```

Both commands print the same result.

```text
name: Ada
score: 42
```

`award(&player, 2)` lets the function update the score. `show(player)`
gives the function read access. Both calls use the same `Player` value.

In `show`, the compiler expands the `const for` loop once per field.
At run time, `field` reads the current value of each field. Try adding
`level: i32,` to `Player` and `level: 3` to the initializer. Run the
program again. The same `show` function now prints `level: 3` too.

Run `carven compile score.cv --stdout` and look for `(value).score` in the
generated C++. That line reads the score after the compiler has expanded
the loop.

In the [live update example](docs/interop/hosting.md), C++ keeps the game
state while Carven computes the score. The host replaces `points + 10` with
`points * 2` during play. With the same input of 100, a call submitted before
the update returns 110 and one submitted afterwards returns 200.

For a gentler introduction, start with [your first program](docs/learn/first-program.md).
To see how a library uses [static reflection](docs/language/reflection.md),
explore the [configuration parser](examples/config_inspector/options.cv).

Carven’s compiler and build scripts are themselves written in Carven.
The [design principles](docs/development/principles.md) explain how Carven
makes ownership transfers, failure handling and the cost of abstractions
visible to readers.

## Install

Download the [Carven 0.2.0 toolchain](https://github.com/ryblust/carven/releases)
for your platform. Extract the complete archive into an empty directory,
add its `bin` directory to your `PATH` and check that `carven --version`
prints `carven 0.2.0`.

See [installation and VS Code setup](docs/toolchain/install.md) for platform
requirements. To build the compiler from source, follow the
[bootstrap guide](docs/development/README.md).

## Start a project

```sh
carven init hello
cd hello
carven run
```

The new project prints `Hello, Carven!`. Replace `src/main.cv` with the
contents of `score.cv` above and run `carven run` again to print the player record.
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
