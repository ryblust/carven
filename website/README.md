# Carven website

This directory contains the bilingual website and the [Playground client](src/playground/README.md).
The [project documentation](../docs/README.md) supplies both languages.
Edit Markdown under `docs/` and `docs/zh/`. The first heading supplies the title.
The numbered links in the learning indexes determine lesson order.
The Playground loads four runnable projects from [examples/](../examples/).
Edit the programs there. If a project adds a source or input file, update
the file list in [ContentRepository.ts](scripts/content/ContentRepository.ts).
The build resolves repository links and generates one route per language.
Mark a standalone example with a `carven run` fence to enable execution.

Run `carven interpret scripts/docs/reference.cv` in the repository root with the matching
SDK to update the shared module pages and declaration index. Use
`carven interpret scripts/docs/reference.cv -- --check` to verify them. A reading build
uses the checked-in files and needs no compiler.

`scripts/docs/reference.cv` uses the same standard library inventory as `carven doc`.
Both languages use `docs/standard/api/symbols.json` for signatures, call
forms, declaration notes and diagnostic codes. Edit the declaration or the
compiler’s description, then regenerate the index. Keep tutorials and
worked examples in the linked guides.

Translate SDK notes and diagnostic titles in `docs/zh/standard/symbols.json`.
Each key is the exact English source text. When that text changes, the site
shows the current English version until the translation is updated. The
compiler supplies every identifier, call form and signature for both languages.

## Read the site locally

Use Node.js 26 and pnpm 12.30.1. Run these commands from `website/`.

```sh
pnpm install --frozen-lockfile
pnpm build:reader
pnpm check:links
pnpm test:reader
pnpm preview
```

Open the local address printed by Vite. The reading build writes `dist/client/`.
It keeps navigation, search, examples and copying available without a browser compiler.
Use `pnpm dev` for live editing. Run `pnpm format:check` to check formatting.
To test a URL prefix, set the same `BASE_PATH` for the build, link check and preview.

## Validate the Playground

Use the [browser build instructions](wasm/README.md)
to set up WASI SDK 34. From the repository root, run
`build/release/bin/carven interpret scripts/docs/website.cv`. The script prepares
`public/playground-assets/` for this checkout. Keep the generated files out
of Git.

- `carven.wasm` and `crafts.json` provide the reactor and virtual source files.
- `compiler-revision.txt` records the compiler snapshot as a SHA-256 fingerprint.
- `LICENSE.txt` and `THIRD-PARTY-NOTICES.txt` accompany the packaged compiler.

To require a specific compiler build, set `CARVEN_SNAPSHOT` to its fingerprint.
Run `pnpm build`, `pnpm test` and `pnpm check:links`. The build checks the
SHA-256 of the concatenated lowercase SHA-256 hex digests of the WASM and
Craft files, in that order. It checks the reactor interface, size limits and
source package format before replacing the preview.

## Publish to GitHub Pages

Run **Publish website** on `main` after publishing a GitHub Release.
The workflow checks out the latest stable tag and verifies the matching
Linux toolchain against its release digest. It builds the Playground and
both languages under the repository path, runs the link checks and tests,
then deploys `dist/client` to Pages. The reading build is for validation only.

## Generated files

| Location                                    | Produced by                 | Purpose                                                                  |
| ------------------------------------------- | --------------------------- | ------------------------------------------------------------------------ |
| `docs/standard/api/` at the repository root | `scripts/docs/reference.cv` | Shared API pages and symbol index, tracked for GitHub and reading builds |
| `src/generated/`                            | Effect content pipeline     | Page content, route definitions, navigation and search data              |
| `src/routeTree.gen.ts`                      | TanStack Router             | Route types and page imports                                             |
| `public/playground-assets/`                 | `scripts/docs/website.cv`   | Browser compiler, Craft sources and notices                              |
| `dist/client/`                              | Vite and TanStack Start     | Static site to serve                                                     |

A reading build and a full build share the output directory. Run the full
build last to preview executable examples. Edit Markdown under the root
`docs/` tree and change page rendering here.
