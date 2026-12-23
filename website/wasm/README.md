# Build the browser compiler

Use a Release compiler from this checkout, Node.js 26 and WASI SDK 34.0
with preview 1. Set `WASI_SDK_PATH` to the unpacked SDK root. From the
repository root, run

```sh
build/release/bin/carven interpret scripts/docs/website.cv
```

The [website script](../../scripts/docs/website.cv) submits a Release
plan to `std::build`. Carven translates the Playground and Hosting entries
together. The WASI SDK's `clang++` compiles the C++23 units with `-O3`,
full LTO, exceptions off and RTTI off. The linker builds a reactor with a
2 MiB stack and exports `carven_execute` and `carven_close` so sessions can
survive between calls.

The browser source library owns the I/O and process headers for this
product. It supplies the in-memory output sink and registers the operations
available to scripts. It exposes no host process launcher. Keep this choice
local to the browser target when adding a host operation. Other targets
use the SDK defaults.

The reactor is written to `build/browser/release/bin/carven.wasm`.
[package.mjs](package.mjs) checks the WASI revisions against the notices
and packages the reactor and matching Craft sources in
`website/public/playground-assets`. Run the [website checks](../README.md#validate-the-playground)
before publishing.
