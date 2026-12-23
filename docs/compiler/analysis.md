# Semantic analysis and reuse

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/compiler/analysis.md)

To check a call, the compiler needs the function’s signature. It can
resolve the name and check the arguments before it finishes checking
the function body.

## From names to checked operations

[Analysis requests](../../src/compilation/analysis.cv) select a purpose and
prepare the relevant sources. The [program session](../../src/semantic/program/)
tracks which declaration each name refers to, its signature, its generic
instances, and the results of checking each body.

Resolve names in the importing scope. Preserve the identity of the declared
item through aliases and generic substitutions. Use [canonical types](../../src/semantic/type/)
for equality and representation decisions. Render names for the reader only
after resolving them. A display name cannot distinguish declarations in
different modules.

A checked call carries its target, argument access, result and possible
failures. For a generic call, keep the concrete arguments that selected the
instance. Report errors at the definition whenever the available inputs suffice.
Defer checks that require a concrete argument until instantiation. The
selected body must satisfy its signature, with or without optimization.

## Storage and control flow

[Access analysis](../../src/semantic/flow/access/) follows places through
fields, indexes, calls and control-flow joins. Two expressions with the same
type can grant different access. For example, projecting a field of a
writable record preserves the underlying location. Returning an ordinary
value from a function creates a separate result.

Track availability after a transfer, borrows derived from owners, invalidating
writes, escaping captures and pointer null checks. Native providers own the lifetime of externally supplied objects. At a join, retain only facts
justified on each incoming path that can continue. Treat failure exits and
normal returns separately. A function's declared failures describe its
interface even when one implementation happens to use fewer cases.

## Editor results and incremental builds

An editor can request a declaration or an available constant in an incomplete
snapshot. Record what the compiler checked and which inputs it used. Report an
unresolved dependency at the affected use. A result usable for the current
snapshot needs additional input checks before reuse after an edit.

[Semantic products](../../src/semantic/product/) record reusable facts and
dependencies. Before reusing a result, verify the imported declarations, selected
instances and external inputs that contributed to it. Adjust source
positions only when their source association remains valid. A changed function
body can invalidate a static caller even if its signature stays the same.

To test reuse, edit a definition, change an import, introduce an error, then
undo each change. Compare diagnostics, definitions, generated output and
execution with a fresh request. Inspect [workspace state](../../tools/workspace/)
for editor coverage and [product reuse](../../src/compilation/reuse.cv)
for artifact identity.
