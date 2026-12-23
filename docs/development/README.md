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
carven interpret scripts/toolchain/bootstrap.cv
build/release/bin/carven interpret tests/run.cv
build/release/bin/carven interpret scripts/toolchain/install.cv -- "$HOME/tools/carven"
"$HOME/tools/carven/bin/carven" --version
```

The installed compiler interprets [bootstrap.cv](../../scripts/toolchain/bootstrap.cv).
It builds a first compiler in a separate workspace. That compiler builds
the distribution group from the checkout. The test driver uses the built
compiler. Install with that same compiler after the tests pass.

The bootstrap uses the paired xclang. To supply an archive, pass
`-- --xclang-archive PATH.tar.xz` to the bootstrap script. Keep the native
SDK available on the build host. The [xclang setup](../../scripts/toolchain/xclang.cv)
checks the archive against the host and expected digest.

- With an explicit prefix, add `PREFIX/bin` to your path. On macOS and
  Linux, `--bin-dir DIR` creates command links in a separate directory.
- With no prefix, the installer uses `$XDG_DATA_HOME/carven` or
  `~/.local/share/carven` and creates links in `~/.local/bin` on macOS and
  Linux. On Windows it uses `%LOCALAPPDATA%\Carven`.
- To package a complete installation, run
  `build/release/bin/carven interpret scripts/toolchain/install.cv -- --archive carven.tar.gz`
  with a fresh destination. Distribute the corresponding checksum.

## Bootstrap on CI

The [CI workflow](../../.github/workflows/ci.yml) downloads the latest
released Carven toolchain for each host. Its compiler runs the same
`scripts/toolchain/bootstrap.cv` command as a local build. CI selects the latest stable
xclang once for all hosts and verifies each package against its release
digest. To reproduce that build with a different xclang than the checkout
specifies, set `CARVEN_XCLANG_SHA256` to the verified digest for your host.

CI reuses the bundled xclang when its digest matches the selected release.
Otherwise the bootstrap script verifies and stages the selected xclang
archive. A missing or invalid toolchain package stops the build.
Use the C++ seed below to start on a host without a compatible compiler.

Run [Distribution](../../.github/workflows/distribution.yml) on the exact
commit that passed CI. It collects the artifacts. Unpack the result and
verify the toolchains and source seed against their checksums. Upload the
archives, checksum files and VS Code extension as individual GitHub Release
assets. Preserve the filenames so CI can find each platform package. After
publishing, run [Publish website](../../.github/workflows/pages.yml) on
`main` and check the next bootstrap on all three hosts.

## Start from C++ sources

On a macOS machine with a working toolchain, run `carven interpret scripts/toolchain/seed.cv`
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

On Windows x86-64 use the MinGW driver from xclang. Set `XCLANG` in
Git Bash and run these commands in the seed directory. The initial
interpreter evaluates nested expressions on the native stack. Reserve
32 MiB of stack space when linking this executable.

```sh
sha256sum -c SHA256SUMS
mkdir -p bin
"$XCLANG/bin/clang++.exe" @build.rsp -Wl,--stack,33554432 -o bin/carven.exe
bin/carven.exe --version
```

Keep `bin/carven` with its sibling `crafts`. Return to the matching source
checkout and run the bootstrap with the absolute path to that compiler and
the host xclang archive. Verify the resulting installation by building
[the examples](../../examples/README.md) outside the checkout.

## Generate the reference

From the repository root, run `carven interpret scripts/docs/reference.cv` with the SDK built
from this checkout. The script calls `Project.standard` once for the declaration signatures,
documentation and diagnostic rules that `carven doc` uses. It generates
the GitHub module pages and the index for both languages on the website.
Run `carven interpret scripts/docs/reference.cv -- --check` to detect stale files without
writing them.

The [website build](../../website/README.md) reads the English and Chinese
pages directly from `docs/`. Keep the two lesson indexes in the same order.

## Repository scripts

The [build plan](../../build.cv) stays at the repository root. Run the
[maintenance scripts](../../scripts/) from that directory. The [tools](../../tools/)
directory contains the sources for the formatter, analyzer, language server
and Hosting library.

[Standard analysis](../../crafts/carven/std/analysis.cv) is the API used by
[review scripts](../../scripts/review/). The [analyzer](../../tools/analyzer/)
serves project queries. For example, run
`carven interpret scripts/review/impact.cv -- examples` from the source root.
Save an edit in the example project, then press Enter to see which modules
the change affects.

The [toolchain scripts](../../scripts/toolchain/) bootstrap the compiler,
install the SDK and export the source seed. Their [platform module](../../scripts/toolchain/platform.cv)
selects system tools for copying, archiving and checksums.
