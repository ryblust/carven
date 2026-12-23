# Compiler architecture

[Documentation](../README.md) · [中文](../zh/compiler/README.md)

The interpreter, editor and C++ generator agree on what a call means
because all three use the declarations and operations checked by the
compiler. Each command requests the parts it needs.

## Follow a request

| Step | Responsibility | Source |
| --- | --- | --- |
| Select the action | Interpret command options, select the project host and report results | [Command entry](../../src/carven.cv) |
| Collect source | Resolve roots, module names, imports and source snapshots | [Project](../../src/project/) |
| Parse | Convert source bytes to tokens and syntax with source ranges | [Frontend](../../src/frontend/) |
| Analyze | Resolve declarations, instantiate generics, check access and failures, prepare static work | [Analysis](analysis.md) |
| Execute | Evaluate checked operations with storage, permissions, diagnostics and budgets | [Execution](execution.md) |
| Generate | Select the native product, lower operations and emit C++ | [Backend](backend.md) |
| Publish | Record generated artifacts, their dependencies and reuse decisions | [Compilation](../../src/compilation/) |

To follow one file through these stages, save it as `file.cv` and run
each command in the same directory.

| Command | What to look for |
| --- | --- |
| `carven dump ast file.cv` | How the parser groups expressions |
| `carven check file.cv` | Which uses of names, types or values need correction |
| `carven interpret --trace file.cv` | The order in which operations run |
| `carven compile --stdout file.cv` | How the same operations appear in C++ |

A native build also selects a toolchain, compiles translation units and
links the program or library.

See [how Carven uses semantic facts](optimization.md) for a worked example.

## Where to change a rule

To change an operation, first find its declaration and the code that checks it. Trace the same example through interpretation and native generation.
For an editor discrepancy, compare the same source snapshot, project target,
SDK and position. For an incremental discrepancy, compare the edited project
with a fresh build of those exact inputs. See [testing](../development/testing.md).
