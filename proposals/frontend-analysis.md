# Recoverable frontend analysis

**Status** · Draft

## Summary

In `let x: i32 = missing;`, the declared type of `x` is `i32`.
The initializer has no established value. An editor should explain both
facts, report an independent error farther down the file and still reject
the program for execution. Define how to preserve that distinction through
recovery, incremental queries and cancellation.

## Context

The [concrete syntax view](../src/frontend/parsing/concrete.cv) retains
authored tokens and trivia alongside recovered syntax and missing punctuation.
[Source observations](../src/semantic/observation/model.cv) distinguish known,
unavailable, unrequested and limited results. The [analyzer](../tools/analyzer/diagnostics.cv)
can reuse diagnostics for matching inputs. The [language server](../tools/lsp/worker.cv)
can terminate and reap a worker on cancellation or timeout.

The open questions concern the structure of damaged regions, ownership of
partial types, the cause of each unavailable fact and which completed work
can survive interruption or a change of source.

## Design

### Recovering syntax

Every completed parse within the input and resource limits should account
for the full source. Retain unexpected tokens, their surrounding trivia
and their enclosing damaged region. Missing tokens have zero width. A
typed view must distinguish an absent child from a well-formed one.

Keep speculative parser changes reversible, including diagnostics and
insertions. At an unambiguous boundary, try a bounded insertion. Otherwise
preserve the skipped text up to a recovery point appropriate to the current
production. Each attempt must consume input, leave the production or spend
a finite allowance. Avoid repeated insertion at the same state.

A missing brace inside a function must not promote a nested declaration to
module scope. Preserve the uncertainty when several nestings are plausible.
A formatter should preserve or decline a damaged region. A repair suggested
to the user needs its own applicability check.

### Partial types and causes

A snapshot should own its source, scopes, declarations, partial types and
query evidence independently of successful program publication. Separate
explicit annotations from inferred contracts. Preserve known child facts
when an enclosing expression fails. An expected type supplies context and
cannot stand in for the missing actual type.

| Situation | Evidence to retain | Dependent work |
| --- | --- | --- |
| Malformed import | Source range and visible local declarations | Withhold a unique binding if a missing candidate could compete |
| Unknown initializer | Declared type and unresolved reference | Withhold its value and check independent operands |
| Failed result inference | Originating error and every known parameter | Block calls that need the result and link them to the cause |
| Unknown call effects | Established callee and argument facts, where available | Withhold dependent conclusions about access, loans, nullability, failures and normal return |

Start with names, annotations, calls and local bindings. Specify the
prerequisites for each established fact and show that recovery preserves
them for this fragment. Initially stop the affected body's dependent flow
analysis when an operation is unknown. Continuing past it requires a
conservative rule for each affected analysis.

Record issues independently of the choice to recover or stop. Preserve
codes, severity, typed arguments, source ranges, causes and any edits tied
to the revision. Suppress a derived issue only when an existing cause
accounts for its missing evidence. Deduplicate by producer and issue,
then order by source location with stable tie breakers.

### Queries and revisions

A completed query owns its result, diagnostics, causes and dependencies.
It may describe invalid source. Distinguish an unresolved lookup from a
fact blocked by a specific failure. Track unrequested and interrupted
work in request coverage. Never cache an interruption as a semantic answer.

Begin with conservative dependencies on files, scopes and declarations.
Track candidate sets and failed lookups as well as successful bindings.
Adding a declaration can fix a missing name or make an import ambiguous.
Include configuration, module mapping, toolchain and evaluation permissions.
Validate source positions independently when text changes but a type stays
the same. If an item cannot be matched uniquely after an edit, invalidate it.

Commit query results atomically. Completed children may survive a cancelled
parent if their dependencies remain owned and valid. Never reinterpret a
snapshot-local ID after eviction or worker replacement. Replace diagnostics
only for the coverage a new result actually completes. A cancelled regional
check cannot clear findings elsewhere.

### Publication and execution

Interactive queries may request one expression. Program publication requires
the selected source closure to have valid syntax, imports, declarations,
bodies, inferred contracts, required constants and completed flow checks
under one revision and configuration. Map snapshot identities into the
checked program only after verification. Apply warning policy at the command
boundary. Hiding a diagnostic cannot authorize execution.

Type formation can require evaluation before a whole program exists. Check
each required root and each dynamically requested body before executing it,
including recursion and work limits. A missing value blocks that dependency.
Keep recovery constructs out of executable representations.

Associate observable output with the evaluation that produced it. Preserve
command-specific root selection, event order, execution count and per-root
limits. An editor preview may have narrower permissions than a build.
Use a cached value only when its dependencies, permissions, accounting and
delivery obligations can be established. Otherwise perform the requested
evaluation. Reusing a completed producer must not replay its effects.

### Request control and isolation

| Outcome | Handling |
| --- | --- |
| Source error or language-defined limit | Preserve the issue and independently established facts |
| Cancellation, deadline or configurable resource limit | Return an interrupted result with explicit coverage |
| Unavailable input | Identify the input and affected request |
| Internal fault or unrecoverable exhaustion | Discard the worker and report the failed request from outside it |

Compare stopping a worker with cancelling a query inside a reusable process.
A cooperative design needs a control path that remains responsive during
analysis. Poll at bounded intervals in parsing, dependency processing,
solver worklists and static execution. Discard incomplete reservations
before accepting another request. Cancelling analysis must never inject
a cancellation value into the user's program or run its cleanup code.

Retain the supervisor deadline as a fallback. After a worker failure, use
current document revisions, reject late replies and bound retries of the
same failing input. Preserve available source, version and stage information
outside the failed process. A failed invariant requires isolation even if
malformed source triggered it. Process isolation alone provides no sandbox.
A build consumer publishing generated files must also prevent partial
results from being mistaken for a successful product.

## Open decisions

### OPEN-01 — How should damaged regions be represented?

Compare extending the existing token and syntax views with a unified
lossless tree. Use the handwritten parser and whole-file reparsing as the
baseline. Measure retained bytes, duplicate structure, recovered declarations
and cascading diagnostics for imports, parameter and type argument lists,
expressions, members, nested interpolation and mismatched delimiters.

### OPEN-02 — Which queries must complete together?

Compare independent declaration, signature, body and constant queries on
forward references, recursive inference, generics and static dependencies.
Reserve identities for recursive declarations. Solve mutually dependent
contracts together where required. Distinguish a language-forbidden cycle
from a scheduler fault. Demonstrate correct invalidation before using
unchanged semantic results to stop propagation.

### OPEN-03 — Who delivers static output?

Classify roots whose values alone can be reused and those requiring fresh
execution or delivery. Exercise a type block first encountered in a discarded
branch, an output-producing initializer followed by a failure, an unavailable
host read and a test omitted by a production check. Decide which events
survive cancellation and how a retry avoids duplicate delivery.

## Deferred work

- **DEFER-01** Revisit formal reasoning about typed holes, execution through
  holes, solver-assisted localization or dynamic witnesses only for a
  demonstrated gap in causal diagnostics. Each technique needs evidence
  for Carven's ownership and effect rules.
- **DEFER-02** Consider subtree parsing when whole-file parsing dominates
  editing latency. Require the same syntax and diagnostic coverage.
- **DEFER-03** Consider persistent or parallel query storage and scheduling
  after in-memory reuse shows a measurable bottleneck. Concurrent queries
  need a rule for detecting waits that cannot make progress.

## Validation

### Acceptance cases from the editor

- Request completion inside an unfinished call such as
  `println(active_case(event).` before typing the closing tokens. Also
  request Hover on a completed field in a later argument. Repair an
  independent error above the call and compare both responses.
- Fail one file-backed constant while hovering an independent token list.
  Keep its current value and distinguish a blocked initializer from a
  missing type. Editing an input, changing permissions and undoing the edit
  must each yield the same visible facts as a fresh analysis.
- Check a shadowed name and an unrelated body after an error. Compare
  completion, signature help, diagnostics and reference coverage. A local
  answer does not establish enough coverage to edit every reference.

### Cross-request checks

- Reconstruct the original bytes from real tokens and trivia, including
  rejected lexemes. Check spans, zero-width insertions and bounded recovery
  on truncated and fuzzed inputs. Preserve reproducers in isolated runs.
- Compare fresh and reused answers after an edit, undo, import change,
  renamed declaration, changed inferred failure, generic substitution,
  configuration change and repair of invalid source. Verify known facts,
  causes, source ranges and diagnostic coverage.
- Interrupt each commit boundary. Retry with a larger budget. Inject a
  worker crash, allocation failure, stuck worker and late reply. Verify
  that the supervisor remains responsive, old findings retain their original
  revision and no partial program becomes executable.
- Compare cold and warm evaluation with the same permissions, selected
  roots and work limits. Check output ordering and exactly-once delivery
  where required.
- Measure syntax and Hover p50 and p95 latency, cancellation delay, full
  check throughput, cache hits, peak memory, retained snapshots, startup
  and transport cost on reproducible edits. Compare equivalent coverage.

## References

### Production architecture

- [rust-analyzer architecture](https://rust-analyzer.github.io/book/contributing/architecture.html)
- [Clang error handling and Recovery AST](https://clang.llvm.org/docs/InternalsManual.html#error-handling)
- [rustc query system](https://rustc-dev-guide.rust-lang.org/query.html)
- [rustc ErrorGuaranteed](https://rustc-dev-guide.rust-lang.org/diagnostics/error-guaranteed.html)
- [TypeScript language service API](https://github.com/Microsoft/TypeScript/wiki/Using-the-Language-Service-API)
- [TypeScript 5.6 region-prioritized diagnostics](https://devblogs.microsoft.com/typescript/announcing-typescript-5-6/)
- [LLVM assertions and error handling](https://llvm.org/docs/CodingStandards.html#assert-liberally)
- [LLVM CrashRecoveryContext limitations](https://llvm.org/doxygen/classllvm_1_1CrashRecoveryContext.html)

### Research

- Diekmann and Tratt. [Don't Panic! Better, Fewer, Syntax Errors for LR Parsers](https://soft-dev.org/pubs/html/diekmann_tratt__dont_panic/). ECOOP 2020.
- Zhao et al. [Total Type Error Localization and Recovery with Holes](https://hazel.org/papers/marking-popl24.pdf). POPL 2024.
- Zwaan, van Antwerpen, and Visser. [Incremental Type-Checking for Free](https://aronzwaan.github.io/assets/oopsla22.pdf). OOPSLA 2022.
- Mokhov, Mitchell, and Peyton Jones. [Build Systems à la Carte](https://www.microsoft.com/en-us/research/publication/build-systems-la-carte/). ICFP 2018.
- Carroll. [Type error debugging in Hazel](https://www.cl.cam.ac.uk/techreports/UCAM-CL-TR-1006.html). Cambridge technical report UCAM-CL-TR-1006, July 2026 (based on a May 2025 dissertation).
