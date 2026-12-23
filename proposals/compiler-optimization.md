# Compiler costs and C++ realization

**Status** · Exploration

## Summary

Identify work that a compiler request or generated program can avoid while
preserving source behavior. Select experiments independently. Faster checking,
lower edit latency, cheaper native compilation and faster generated programs
can favor different changes.

## Design

### Reuse of compiler facts

Start with a measured cost, the operation responsible and the smallest change
to its consumer. Reuse checked types, access, backing, effects and value facts.
Record target choices in existing lowering plans. Keep source legality and
diagnostics with the semantic analysis that establishes them.

Consider another intermediate representation only if concrete consumers need
the same information and extending existing plans has a demonstrated cost or
expressiveness limit. Show which work disappears, who verifies the new form,
how it preserves source locations and how long both forms coexist. Include
construction, translation, invalidation and peak memory in the comparison.

### Interpreter calls

Small helpers in recursive predicates, element projections and collection
operations can spend much of their time preparing calls. Separate the cost of
resolving an instance, binding arguments, allocating a frame, executing the
body and unwinding. Compare preparing a reusable call description, reducing
per-call storage and skipping materialization of a type-only result.

Exercise nested calls with different arguments to the same instance. Keep
locals, aliases, backing generations and cleanup specific to each activation.
A projection with no payload can still have an effectful operand. Preserve
argument order, failures, restricted operations, static output, evaluation
budgets and diagnostic call traces. Compare ordinary helpers and their real
callers across input sizes to distinguish per-call cost from algorithmic work.

### Data and query reuse

Measure repeated lookups, state copies and index construction within one
request before extending cache lifetimes. Candidates include compact ownership
relations, sharing unchanged state at control-flow joins and indexing repeated
source lookups. Check convergence, diagnostic witnesses and exact token spans.

The compiler already reuses validated semantic products. For a sequence of
edits, identify which products were invalidated and what work still repeats.
Compare a smaller dependency unit with keeping the same products alive across
requests. Account for loading, validation, hashing, serialization, transport,
retained memory and startup on a cold request.

Key results by the inputs that determine them. Include configuration, source
revisions, instance arguments, static inputs, failed lookups and competing
declarations. Check changed dependencies even when the consumer text is
unchanged. A cancelled or superseded request must release its resources and
cannot publish stale results. Compare every revision with a clean analysis,
including diagnostics, static effects and generated output.

### Bounded parallel work

The analyzer and formatter already process independent inputs in parallel.
For another stage, measure the distribution of job costs and identify the
serial work before launching jobs. Compare sequential execution with bounded
batches over immutable inputs, private scratch space and disjoint results.

Count the caller in the execution budget. Bound nested work and account for
concurrent native builds. A worker waiting on nested work must be able to make
progress when the budget is one. Join all jobs before releasing their inputs.
Define when cancellation prevents a job from starting and how started jobs
finish. Publish results, diagnostics and failures in the required order. Keep
observable writes behind the same success conditions as sequential execution.

### Generated C++

Inspect what survives direct result construction, ownership handoff and
existing async composition. Use a minimal example for each remaining copy,
temporary or check.

- **Snapshots.** A stable descriptor can still refer to mutable data. Follow
  aliases, callbacks, Write and Take across later operands before reusing a
  Read. Check whether the original read creates an independent owner.
- **Delivery.** Keep direct construction for immovable values. A later failure
  must clean up exactly the completed objects. Exercise guard rejection,
  rethrow, early return, suspension and cancellation where applicable.
- **Local facts.** A known result can still require evaluation. For example,
  `touch() && false` calls `touch`, while `false && touch()` skips it.
  Invalidate facts after overlapping writes. Remove a bounds check only when
  the proof covers the accessed storage and current length.
- **Shared constants.** Compare one constant-initialized definition with a
  compact index or facts at a use site. Preserve shared backing and identity.
  Measure header fan-out, startup, binary size and rebuilds after one table
  entry changes. Check whether facts survive separate compilation.
- **Control flow.** Test a successful assertion followed by a SIMD load.
  A proof must cover the whole window without overflow, including a short
  tail. Check empty inputs, Write aliases, exceptional exits and the original
  failure site. A function with no successful result may still return a
  typed failure. Keep that distinction when pruning continuations.
- **Reachability.** Compare a data-only consumer, read-only query and hosted
  action. Count native objects selected by each. Verify indirect calls,
  exported entry points and opaque C++ references before dropping a unit.
  Try separating module dependencies first.

### Rebuild after relocation

Rebuild the same sources from two differently named directories. In a
macOS arm64 trial, the compiler executables occupied 8,466,800 and 8,483,312
bytes. Both contained absolute paths to the native executor and Vector
header. This establishes one source of differences. Check generated paths,
debug records, archive metadata and signing separately before attributing
the size change. Compare native prefix mapping with logical source names
at emission. Preserve actionable diagnostics and debugger lookup after
relocation. Track functional equivalence and byte identity separately.

### Formatting and output

Existing writers use width bounds and direct conversions. Measure remaining
capacity growth, intermediate strings and conversion time separately. Compare
a tighter reservation with direct composition into the final destination.
Preserve observable capacity, argument snapshots, formatting order and the
output prefix visible on failure. Avoid a sizing pass that repeats callbacks.

A replacement converter must match spelling, rounding, exceptional values,
widths, UTF-8 handling and error behavior across supported targets. Include
generated code size and native compilation in the comparison.

## Validation

Use a matching installation and the runner in `benchmarks/`.

```sh
cd benchmarks
carven interpret run.cv -- --help
```

Use `timings semantic` for stage costs, `compile` and `incremental` for
compiler and build workloads, and `editor` for edit latency. Pair a focused
interpreter workload with a representative program. Use a generated-program
suite such as `json` for runtime claims.

Record revisions, inputs, compiler mode and toolchain. Alternate baseline and
candidate runs. Report sample dispersion, wall and CPU time, peak resident
memory, allocations, generated bytes, native build time and runtime for the
affected stages. Measure cold and warm requests separately.

For parallel changes, test budgets of one, two and four with small, skewed,
failing and nested jobs. Use controlled synchronization to verify publication,
visibility, cancellation and exactly-once execution. Stop when gains remain
within noise, depend on unrealistic input sizes or shift excessive cost to
another stage.

## References

- [rustc incremental compilation](https://rustc-dev-guide.rust-lang.org/queries/incremental-compilation-in-detail.html)
