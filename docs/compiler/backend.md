# C++ generation

[Documentation](../README.md) · [中文](../zh/compiler/backend.md)

The backend follows calls and type dependencies from each entry point
to decide which functions and types to include in the generated C++.
It then chooses how to represent each operation the compiler has checked.

| Decision | Implementation |
| --- | --- |
| Select roots, reachable implementations, required layouts and includes | [Product planning](../../src/backend/product/) |
| Choose names, layouts, constant storage and target expressions | [Target representation](../../src/backend/target/) |
| Preserve evaluation order and choose result destinations | [Lowering](../../src/backend/lowering/) |
| Write declarations, definitions, entry adapters and API headers | [C++ emission](../../src/backend/cpp/) |

## Select the product

A program, a library and a test executable can share module sources while
having different roots. Keep exported C++ entry points even if no Carven code calls them. Distinguish needing a declaration or complete layout from needing
an executable implementation. Preserve targets that a live indirect call
or an opaque native use can still select. Resolve native implementation
requirements with the SDK used by the product.

## Represent values

Choose how to represent a value based on its type and how the caller uses it. A frozen
value may be a literal, a local constant or shared backing storage. Preserve
the identity and lifetime of borrowed views. When emitting a built-in,
follow the checked argument access, bounds, failure and result contract.
Use the same declaration identity for an API type in each generated header.

For a call, evaluate each operand once in source order. Keep a temporary
when later evaluation can invalidate a read, a failure needs cleanup or a
result must stay alive. Construct a success or failure directly in its
destination when legal. Confirm that eliminating a move preserves destruction,
aliasing and observable effects.

## Inspect a change

1. Compare `carven compile --stdout=all file.cv` with the original function.
   Trace each generated temporary to its source operation.
2. Check the [manifest and public headers](../toolchain/artifacts.md).
   Compile a C++ caller that includes only the intended public header.
3. Compare results, failures and source locations across execution modes.
   Change a dependency and repeat the build. Confirm which translation
   units were rebuilt and whether unchanged objects were reused.
4. Review names and line breaks separately from code size, compile time and
   runtime. Measure the optimized program before attributing a cost to a
   C++ expression.
