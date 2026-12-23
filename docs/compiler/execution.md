# Execution and host services

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/compiler/execution.md)

Carven can evaluate code while it compiles a program or while an
application runs a script. In both cases the host controls which files
and services the code can use.

## Static requests

The compiler may need a value to initialize a binding, form a type,
select a static branch or access a field through reflection. The [constant evaluator](../../src/semantic/constant/)
separates requests it can resolve immediately from requests that depend on
a concrete input. An unavailable input, an invalid expression and a failure
during evaluation require different diagnostics.

An ordinary `if` decides which statements run. The compiler can still need
a local constant from either branch while preparing the program. In a
branch discarded by `const if`, it checks what it can establish independently
and skips the initializer. See the
[language reference](../language/constants.md).

## Running the program

The [execution machine](../../src/evaluation/execution/) drives calls,
operations, loops and task progress. Frames preserve return destinations,
active handlers and locations for diagnostics. [Value storage](../../src/evaluation/value/)
distinguishes initialized values, addresses and ownership transfer. Freezing
a static result preserves the storage relationships a later read needs.

When optimizing a small call, compare the chosen callee, evaluation order,
failure path, cleanup, step budget and trace with the ordinary call path.
An async operation can suspend. Keep the state required to resume or cancel
it. Distinguish a pending external completion from an internal wait with no
producer able to run. Exhausting an execution budget is a separate outcome.

## Crossing a boundary

A native declaration describes a call. [Host bindings](../../src/evaluation/native/)
supply the implementation, verify how values cross the boundary and
check the permissions of the current environment. A matching C++ signature alone cannot authorize a file
read or start a process. Reusing prepared code preserves its requirements.

For a reusable computation, record observed inputs and output ownership.
Before reuse, check the relevant source and external observations and the
caller's permission. If the editor cannot obtain a value, preserve independent
facts such as the declaration and type. Use [Hosting](../interop/hosting.md)
when an application owns the execution loop.

## Running in a browser

The [Playground entry](../../website/wasm/entry.cv) reads a virtual
project supplied by the browser. It uses the same project analysis for
checking and C++ preview. When you select **Run**, the interpreter limits the number of steps and
uses the host operations supplied by the browser adapter. The host
provides input and collects output. For example, a file read can only see
files the host makes available to the program.
