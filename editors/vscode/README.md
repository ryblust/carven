# Carven for VS Code

Language support for Carven, including diagnostics, code completion, hover, Go to Definition, and semantic highlighting.

With a matching Carven language server, read-only runtime bindings such as `let` use your theme’s ordinary variable style. Compile-time constants keep the theme’s constant style.

## Get started

[Install Carven](https://github.com/ryblust/carven#install), make sure `carven-lsp` is on your `PATH`, then open a trusted project folder and a `.cv` file. For remote workspaces, install Carven on the remote host.

## Commands

- **Carven: Reload Project** reloads the project after changes to `build.cv`.
- **Carven: Restart Language Server** restarts the server after a toolchain update.

Set `carven.serverPath` if the server is outside your `PATH`. Set `carven.target` to select a build target.
