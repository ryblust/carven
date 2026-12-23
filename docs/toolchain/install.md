# Install Carven

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/toolchain/install.md)

Choose a [release archive](https://github.com/ryblust/carven/releases) for
your operating system, CPU and C library. Check its published checksum.
Extract the archive into an empty directory, preserving executable permissions
and symbolic links. The directory containing `bin`, `crafts`, `lib` and
`xclang` is the toolchain prefix.

On macOS or Linux, add the prefix's `bin` to your shell path. For example,
use these commands for a toolchain under `$HOME/tools/carven`.

```sh
export PATH="$HOME/tools/carven/bin:$PATH"
carven --version
carven help
```

In Windows PowerShell, use these commands for `$HOME\tools\carven`.

```powershell
$env:Path = "$HOME\tools\carven\bin;$env:Path"
carven --version
carven help
```

These changes apply to the current shell. Set the same path in your shell
profile or user environment for future sessions. Keep the prefix together
when moving it. To install from a checkout, see [Build Carven](../development/README.md).

## Verify both execution modes

In an empty working directory, run:

```sh
carven init hello
cd hello
carven interpret src/main.cv
carven run
```

Both programs print `Hello, Carven!`. The final command uses the bundled C++ toolchain. On macOS, install the Command Line
Tools or Xcode so the compiler can find the system SDK. If interpretation
works and the native build fails, check the selected compiler, SDK and
linker in the build diagnostic.

## VS Code

Install the Carven extension for VS Code. For a local VSIX, run **Extensions:
Install from VSIX…** and choose the package. Open the project folder, trust
it if you trust its contents, and open `src/main.cv`. For a remote workspace,
install the tools on the remote host.

Type `"abc".` in an expression to see text operations. Hover over a name to
read its type and available documentation. Use **Go to Definition** to
follow a source declaration. The [token lesson](../learn/tokens.md)
demonstrates static evaluation.

| Setting or command | When to use it |
| --- | --- |
| `carven.serverPath` | Set the full path to `carven-lsp` if VS Code has a different search path |
| `carven.target` | Select a target in a multi-target project. Leave it empty for the project default |
| **Carven: Reload Project** | Refresh the active plan after changing `build.cv` |
| **Carven: Restart Language Server** | Switch to an updated installation |

Keep the editor, terminal and build scripts on the same SDK when comparing
results. Save pending edits before comparing an editor diagnostic with a file
checked from the terminal.
