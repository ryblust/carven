# AGENTS.md

Carven's bilingual documentation website uses React, TanStack Start and Vite,
with a WASM compiler for the browser Playground.

## Documentation

- [Local preview and build](README.md)
- [Browser execution](src/playground/README.md)

## Documentation style

Use [ASD-STE100 writing principles](https://www.asd-ste100.org/assets/files/ASD-STE100_ISSUE9.pdf)
as editorial guidance. Explain the task before introducing its syntax or technical terms.
Give instructions as direct actions, with prerequisites first. Develop explanations
gradually, with one topic per paragraph. Use consistent terms and keep API names exact.
Review the English text first, then adapt the Chinese text for natural reading.
Preserve technical meaning when shortening sentences. Use human review rather than
sentence-length checks in CI.

## Build and validation

Run the pnpm commands in [README.md](README.md) from `website/`. A reading
preview can run without the compiler. Use the full build and test commands
to validate a matching browser compiler.

## Test scope

Test observable website behavior at the layer that owns it. Use one representative
scenario per distinct behavior. Do not repeat complete workflows for each locale,
old preset, or previous storage format. Check translated output separately from
shared interaction logic. Keep language semantics in the compiler tests.
Cover asset loading, host bindings, command transport and execution in the
website WASI tests. Verify runnable examples with the matching compiler
when updating the shared documentation.
