# Build the browser compiler

Use a Release compiler built from this checkout, CMake 3.21 or later,
Ninja, Node.js 26 and the WASI SDK 34.0 preview 1 toolchain. Set
`WASI_SDK_PATH` to the unpacked SDK. Run from the repository root.

```sh
build/release/bin/carven interpret website.cv
```

The [website script](../../website.cv) runs CMake with the compiler that
interprets it. It builds the reactor in `build/browser` and writes the five
packaged files directly to `website/public/playground-assets`.
Then run [the full website checks](../README.md#validate-the-playground).

The project translates both entry modules in one call. CMake uses the
generated files selected in `native_sources`. The browser host supplies its
own I/O and registered operations, so this target selects its native sources
explicitly. CMake handles the precompiled header, object dependencies and
reactor link. Node packages the binary with the Craft sources from the same
manifest and checks the SDK revisions against the bundled notices.
