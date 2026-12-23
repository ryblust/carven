# AGENTS.md

Carven is a self-hosted compiler. It interprets `.cv` files and generates
C++ for native builds.

## Documentation

- `docs/README.md` and `docs/zh/README.md` cover the language and tools.
- `docs/development/conventions.md` covers modules, naming, ownership and failures.
- `docs/compiler/README.md` describes analysis, execution and C++ generation.
- `docs/development/testing.md` covers test scope, fixtures and measurements.
- `docs/development/roadmap.md` tracks open work and acceptance criteria.
- `tests/integration/README.md` covers CMake, Xmake and external consumers.
- `website/AGENTS.md` covers the bilingual website and browser Playground.

## Build and validation

- Use a matching Carven installation. Run commands from the repository root.
- Build the compiler with `carven build --release carven` before testing.
- Run the relevant test groups or the full suite.

```sh
carven test -g compiler
carven test -g build
carven test -g format
carven test -g editor
carven test -g interop
carven test --release
```

For changes to the language or standard library, check existing uses across
the repository, editor behavior and both languages of the documentation.
Run `carven interpret scripts/docs/reference.cv -- --check` to verify the API reference.

## Build-state recovery

For unexpected compiler, toolchain or dependency errors, check the active
installation and reproduce with a clean build before changing the compiler.

```sh
carven clean --release
carven interpret scripts/toolchain/bootstrap.cv
build/release/bin/carven interpret tests/run.cv
```
