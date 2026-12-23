# Address observations in semantic execution

**Status** · Exploration

## Summary

A program can format a pointer, compare the resulting strings and use the
answer to choose an array length. Decide whether any additional address
information should be observable during compilation or interpretation, and
how long that information remains meaningful.

## Context

Static formatting of an erased pointer distinguishes null from non-null.
The interpreter can label addresses whose relationship it knows. For
example, the [address tests](../tests/execution/access.cv) compare the label
of a record with that of its first field. A tuple element can have an
unknown relationship to its container. Distinct labels in that case could
falsely imply distinct addresses.

## Design

Choose an observation by the question a consumer needs answered.

| Candidate | What it must define |
| --- | --- |
| Debug identity | Which object or projection a label denotes, and when it may change |
| Virtual address within an execution | Null, aliases, conversion, address reuse and invalidated targets |
| Target memory layout | Target address width, alignment, field offsets, byte access and storage origin |
| Native bridge | ABI, permissions, lifetime, synchronization, reentry and failure |

Preserve established address relationships independently of access rights.
Erasing a read-only C string to `ptr<void>` must preserve the address without
granting Write access. Equal C string literals share backing within a linkage
domain, including across generated modules. Keep compiler-host addresses
private. Assignment to a live owner, transfer and destruction have different
effects on existing pointers. Reinitialization cannot revive an old target.

A restriction applied only when freezing a pointer misses information that
has already influenced text, control flow or a type. Either restrict the
observation at its source or follow its dependencies through each such use.

## Open decisions

### OPEN-03 — What can each execution mode reveal?

For static execution, compare keeping the current display, offering richer
diagnostic output with no program-visible return value, and returning a
stronger identity as ordinary text. For each choice specify whether the
program may retain the result and whether it stays stable within a call,
across roots, between compilations or across targets.

Evaluate interpreter labels separately. Decide how comparison and display
behave after invalidation and when a relationship is unknown. Test these
cases without dereferencing a dangling pointer. A proposed numeric address
also needs a rule for conversions and reuse of storage.

## Deferred work

### DEFER-01 — Shared or cyclic static graphs

Revisit when a consumer needs a retained graph and can identify its roots,
shared nodes, cycles and access permissions. Existing frozen slices already
preserve relationships to their backing storage. A new use should explain
which additional relationship needs to survive.

- Specify eligible targets, typed projections, mutable aliases, external
  resources and graph limits. Promotion cannot repair a dangling pointer.
- Identify reachable nodes before connecting edges. Validate closure and
  permissions before publishing the graph. The observable relationships
  must agree with the address policy.
- Assign target symbols and relocations during lowering. Reconstruct the
  graph with C++20 static initialization across modules, without runtime
  setup or embedded executor identities.

Compare a shared node with two equal-valued independent nodes. Cover subobjects,
permitted cycles, escaping aliases, invalid targets, resource exhaustion and
the lifetime of reconstructed backing in native code.

## Validation

Exercise aliases, distinct equal-valued owners, first-field projections,
Read and Write access, assignment, Take followed by reinitialization, scope
exit and failure cleanup. Check that selecting a target with a side effect
evaluates it once. Include variant replacement if payload addresses are in
scope. Use [the C string fixture](../tests/fixtures/codegen/cstring.cv) for
literal identity across modules and test separate compilation products.

Check each mode against its own expected relationships. Static evaluation
and interpretation share an executor, so agreement alone is weak evidence.
Use native execution as an independent check for shared guarantees. Preserve
alias distinctions when comparing output, along with failure and budget
outcomes.
