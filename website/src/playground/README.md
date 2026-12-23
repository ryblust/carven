# Playground

The browser compiler runs in a Web Worker with a WASI reactor and a virtual
workspace. [Build the website](../../README.md) in this checkout. The reading
preview does not run Carven. The following sections describe the full
Playground and its acceptance tests.

## Projects and paths

Each preset supplies its files and an entry path. **Repository examples**
use the original sources and sample files from [examples/](../../../examples/).
The build preserves paths relative to that directory so that Run and Test
read the same data as the local programs. Stream Collector and Live Gameplay
need a C++ host. Follow the [local instructions](../../../examples/README.md)
to run those two programs.

The other projects use `src/main.cv` or a standalone `main.cv`.

The compiler omits the outermost `src/` from module names. From `src/main.cv`,
both `summary` and `.summary` select `src/summary.cv`. From
`src/frontend/main.cv`, `.summary` selects `src/frontend/summary.cv`; unprefixed
`summary` still starts at the application root. Flat and `src/` files with the
same module name are ambiguous. File operations use project-root paths such as
`data/settings.toml`, independently of the importing source's directory.

Tabs and the file tree select from the same inventory. The tree marks the
declared entry. It opens by default for nested entries on wide screens. On
smaller screens, use **File tree** to open it. Adding a file suggests a unique helper
beside that entry: `src/helper.cv` for `src/main.cv`, or
`src/frontend/helper.cv` for `src/frontend/main.cv`. Suggestions and file creation
avoid flat/`src/` module conflicts. Selecting another file does not change the
program entry.

Edits, program arguments and standard input are saved per project in the browser. Switching projects
restores their separate drafts. Drafts belong to the preset version they were
edited from. A directory-only preset change can migrate known source and input
paths while preserving edits; other preset changes leave older drafts in storage
and open the new example. Reset restores the preset and removes its saved draft.

## Actions and source selection

On narrow screens, use **Source**, **Preview** and **Results** to switch
views. Live examples open in Preview. Switching back to Source preserves the
editor history and the paused position of an animation. Selecting a diagnostic
opens the relevant source file at the reported location.

| Action       | Result and selected sources                                                                   |
| ------------ | --------------------------------------------------------------------------------------------- |
| Check        | Diagnostics and compile-time output for the entry and imported dependencies                   |
| Run          | Interpreter output for the entry and imported dependencies                                    |
| Test         | Runtime and async tests from every project source supplied as a root; skips the program entry |
| Generate C++ | Generated files for the entry and imported dependencies                                       |
| Format       | Formatted contents of the selected file                                                       |
| AST / Tokens | Syntax dump of the selected file                                                              |
| Live preview | Calls a selected function through a persistent hosting session                                |

Static tests run during analysis. Runtime tests run sequentially with separate
budgets; a failed test produces a nonzero exit status. Adding a source file does
not make it a dependency of Run or Check, but Test selects its inline tests too.
Hosting source updates check all project sources before accepting a replacement.

Input files and stdin are installed in a fresh in-memory filesystem for each
ordinary action. File changes do not survive the next invocation. The Files view
shows new or modified text files; generated results never enter saved drafts.
Only an explicit Download click saves a file to the user's computer.

The interpreter supports source closures, async work, collections, channels,
JSON, TOML, SIMD, and the registered file and output bindings. Stdin comes from
the input panel and reaches EOF when consumed. Timers use the WASI host. The
browser cannot launch processes, call arbitrary native C++, or use TCP providers.
Use the local toolchain for those programs. Generate C++ returns source files without launching native tools.

In **Repository examples**, enter one program argument per line. Run passes
each nonempty line to `main(args)`, preserving spaces and quotes. Clear the
field to use the program defaults. For example, run Audio Mixer with an empty
field and then with `0.25` to compare the clipped counts. To use standard input
in Log Analyzer, replace all arguments with `--stdin` and edit **Standard input**.

The execution API accepts an `arguments` array, including empty arguments and
UTF-8 text with newlines. Hosted function calls have separate numeric inputs.

## Live previews

The pricing project calls `quote` in `src/pricing.cv`. Input changes reuse the
accepted program. Update preview applies source edits; a rejected update leaves
the previous implementation active. The page shows the active revision and the
rejected source's diagnostics. Test runs the same project sources separately.

The component studio calls `view(value, selected, language)` in `src/scene.cv`.
It returns a `Scene` defined by the example's `src/ui.cv`; these are example types,
not a standard UI framework. Carven selects text for English or Chinese. React
renders records as components and SVG bars, preserving page inputs and selection
across source updates. Source edits apply automatically after a short pause.

In **Animate an orbit**, edit
`point` in `src/orbit.cv` or adjust the amplitude. The host calls `orbit` on
edits and input changes. It accepts 3–720 points with coordinates in [−1000, 1000],
a period of 1000–60000 ms and 1–6 trails. The browser interpolates the points
between calls. Scrub to pause, edit and compare at the same position. Playback
starts paused when the browser requests reduced motion.

A rejected source update keeps the accepted program. If an accepted program
returns invalid view data, the page keeps the previous picture and reports a
view error; the accepted program remains active. CSS transitions animate the
rendered values and respect reduced-motion preferences.

Hosted calls reuse a dedicated worker and WASM instance. Ordinary actions use
separate instances. Cancelling a busy action terminates its worker and prevents
late results from publishing. A hosted session can restore its last accepted
source after cancellation. Reset, project changes, and navigation close it.
Asynchronous browser service bridges are not implemented.

## Limits and implementation

A workspace has at most 16 files and 256 KiB of text across files, stdin, and
program arguments. Entry source and stdin each have a 64 KiB limit; API program
arguments have a separate 64 KiB limit and at most 256 entries. Text limits count
UTF-8 bytes. Paths are relative and cannot replace packaged Crafts or reserved
compiler files.

`wasi.ts` manages the virtual filesystem. Each ordinary command contains the
action, entry and arguments, separated by NUL bytes. Test includes additional
source roots. Hosting has separate update and call commands. The reactor
exports `carven_execute` and `carven_close`. The client manages workers and
execution deadlines.

## Article examples and validation

A `carven run` or `cv run` fence enables Run on a complete, standalone article
example. The displayed source runs without hidden context. Leave fragments,
multi-file programs, native calls, input-dependent examples, and intentional
errors unmarked. Stop, another run, or article navigation cancels the current run.

Build compiler assets before `pnpm test`. Keep website tests focused on command
transport, host behavior, and user interactions. Check runnable examples
with the matching Carven compiler. Keep language semantics in the compiler
tests. Page tests use jsdom and a worker adapter. Use a browser to inspect
layout and real workers.
