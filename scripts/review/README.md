# Review a change

Run these scripts from the repository root with a matching Carven installation.
Start with a small project. This command takes a snapshot, waits for you to
save an edit, then shows which modules the edit affects.

```sh
carven interpret scripts/review/impact.cv -- examples
```

Use `carven interpret scripts/review/FILE.cv -- ARGUMENTS` for the other
checks. Paths to project files are relative to the project root. The scripts
use [`std::analysis`](../../docs/standard/api/analysis.md) to inspect source
and preview changes in memory. They leave source files untouched.

| Script | Arguments | What to look for |
| --- | --- | --- |
| [impact](impact.cv) | `PROJECT [ENTRY]` | Affected modules and, with an entry, changes to function use |
| [visibility](visibility.cv) | `PROJECT FILE [RESERVED_NAME]...` | Candidates for `private` in Debug and Release. Check external and native callers separately |
| [empty](empty.cv) | `PROJECT ENTRY [--preview FILE...]` | Size comparisons that can use `is_empty()`. Preview checks proposed edits in both profiles |
| [validate](validate.cv) | `PROJECT ENTRY --preview PROJECT_PATH REPLACEMENT_FILE` | Diagnostics and binding changes if the file were replaced |
| [hosting](hosting.cv) | `PROJECT TARGET COMPILED_MODULE UPDATE_MODULE ENTRY...` | Entries declared by both versions. The host checks signatures and permissions |
| [standard](standard.cv) | `save FILE` or `compare FILE` | Save the installed standard API to a new file, then compare it with a different SDK |

[changes.cv](changes.cv) contains shared comparison code. For native C++
checks, build the product first and run
`carven interpret scripts/review/tidy.cv -- --help` to choose a product or
translation unit. This script uses clang-tidy and the build records.
