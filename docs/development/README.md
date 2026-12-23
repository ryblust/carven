# Build Carven

[Documentation](../README.md) · [中文](../zh/development/README.md)

[Design principles](principles.md) · [Conventions](conventions.md) · [Testing](testing.md) · [Roadmap](roadmap.md)

Start with a [complete installation](../toolchain/install.md) that can compile
the checkout. Run commands from the repository root. The examples use a
POSIX shell. On Windows use the corresponding executable paths with `.exe`.

## Work on the compiler

```sh
carven build --release carven
carven run --release carven -- check src/carven.cv
carven test --release compiler-checks
```

The first command builds the compiler target. The second runs that new
compiler against its own entry file. The third exercises its checks.
Use `carven build --release -g distribution` to include the formatter,
analyzer, language server and Hosting library. The [root plan](../../build.cv)
defines target names and group membership.

## Bootstrap and install

Use this sequence to test the combination of the compiler, Standard Craft
and runtime in your checkout. Choose an empty installation prefix.

```sh
carven interpret bootstrap.cv
build/release/bin/carven interpret tests/run.cv
build/release/bin/carven interpret install.cv -- "$HOME/tools/carven"
"$HOME/tools/carven/bin/carven" --version
```

The installed compiler interprets [bootstrap.cv](../../bootstrap.cv).
It builds a first compiler in a separate workspace. That compiler builds
the distribution group from the checkout. The test driver uses the built
compiler. Install with that same compiler after the tests pass.

The bootstrap uses the paired xclang. To supply an archive, pass
`-- --xclang-archive PATH.tar.xz` to the bootstrap script. Keep the native
SDK available on the build host. The [xclang setup](../../tools/setup/xclang.cv)
checks the archive against the host and expected digest.

- With an explicit prefix, add `PREFIX/bin` to your path. On macOS and
  Linux, `--bin-dir DIR` creates command links in a separate directory.
- With no prefix, the installer uses `$XDG_DATA_HOME/carven` or
  `~/.local/share/carven` and creates links in `~/.local/bin` on macOS and
  Linux. On Windows it uses `%LOCALAPPDATA%\Carven`.
- To package a complete installation, run
  `build/release/bin/carven interpret install.cv -- --archive carven.tar.gz`
  with a fresh destination. Distribute the corresponding checksum.

## Bootstrap on CI

The [CI workflow](../../.github/workflows/ci.yml) downloads the latest
released Carven toolchain for each host. Its compiler runs the same
`bootstrap.cv` command as a local build. CI selects the latest stable
xclang once for all hosts and verifies each package against its release
digest. To reproduce that build with a different xclang than the checkout
specifies, set `CARVEN_XCLANG_SHA256` to the verified digest for your host.

For the first release, set the repository variables `CARVEN_SEED_URL`
and `CARVEN_SEED_SHA256` to the HTTPS address and digest of the source
archive below. This selects the C++ route explicitly. Clear both variables
once a compatible toolchain is published. A missing or invalid release
package stops the build.

## Start from C++ sources

On a macOS machine with a working toolchain, run `carven interpret seed.cv`
in the checkout with an unused `build/seed` destination. Transfer that
directory as a unit. The seed contains generated sources, a response file
and the matching Crafts. It builds the initial compiler.

For example, on macOS set `XCLANG` to the extracted xclang directory.
Run these commands from the seed directory.

```sh
shasum -a 256 -c SHA256SUMS
export SDKROOT="$(xcrun --show-sdk-path)"
mkdir -p bin
"$XCLANG/bin/clang++" @build.rsp -o bin/carven
bin/carven --version
```

On Linux use `sha256sum -c SHA256SUMS` and the host's xclang driver.
For a GNU target, ensure the selected sysroot and native libraries use the
intended glibc ABI. Use a toolchain for the machine that will run the first
compiler. Check the target with `clang++ -dumpmachine`.

Keep `bin/carven` with its sibling `crafts`. Return to the matching source
checkout and run the bootstrap with the absolute path to that compiler and
the host xclang archive. Verify the resulting installation by building
[the examples](../../examples/README.md) outside the checkout.

## Generate the reference

From the repository root, run `carven interpret reference.cv` with the SDK built
from this checkout. The script calls `Project.standard` once for the declaration signatures,
documentation and diagnostic rules that `carven doc` uses. It generates
the GitHub module pages and the index for both languages on the website.
Run `carven interpret reference.cv -- --check` to detect stale files without
writing them.

The [website build](../../website/README.md) reads the English and Chinese
pages directly from `docs/`. Keep the two lesson indexes in the same order.

## Repository tools

[Standard analysis](../../crafts/carven/std/analysis.cv) is the API used by
[review scripts](../../tools/review/). The [analyzer](../../tools/analyzer/)
serves project queries. For example, run
`carven interpret tools/review/impact.cv -- examples` from the source root.
Save an edit in the example project, then press Enter to see which modules
the change affects.

[Setup helpers](../../tools/setup/) stage xclang and use Windows system
tools for copying, checksums and cleanup.
