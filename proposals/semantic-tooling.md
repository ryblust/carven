# Verified edits and project review

**Status** · Exploration

## Summary

A rename can pass source checks and still change a field name read by a
serializer. A valid edit can also become stale when an untouched import
changes. Decide what a client needs to know before recommending, applying
or declining a change.

## Context

The [analysis API](../crafts/carven/std/analysis.cv) supports project scans,
overlays, inspection, edit previews and checks against selected entries.
The [visibility review](../scripts/review/visibility.cv) exercises both build
profiles. The [validation tool](../scripts/review/validate.cv) compares the
original and proposed sources. Use these consumers and the existing CLI
reports as baselines for deciding which evidence should travel with a change.

## Design

### What was checked?

Record the property each operation tested and the questions left open.

| Task | Evidence to retain | What can still go wrong |
| --- | --- | --- |
| Resolve a lint finding | Original diagnostic and range, complete edit group, finding after recheck | An overlapping fix changes the same expression |
| Rename a declaration | Selected bindings before and after, affected entries and profiles | A native caller, reflected name or serialized key depends on the old spelling |
| Restrict visibility | References, checked callers and excluded consumers | An unopened dependent or a caller outside the selected target needs the declaration |
| Review a dependency rule | Rule, selected modules, import edges and unresolved lookups | An incomplete import graph hides a forbidden dependency |

Compiler facts determine language validity. A project policy can reject a
valid dependency or native import. Report policy findings separately from
source errors and from operations that could not run. A successful source
check alone cannot establish behavioral equivalence, C++ compatibility or
linkability.

### What does a result cover?

Bind the result to its source bytes, overlays, module mapping, target,
profile, toolchain and evaluation permissions. A session revision identifies
an answer within its session. A client carrying an answer across sessions
needs independent evidence that the relevant inputs still match. A commit
ID omits unsaved edits and local configuration.

Keep request completion, source validity and query coverage separate. A
failed check may retain a useful declaration. An empty reference list from
partial analysis cannot establish absence. Report missing evidence where it
affects a decision, including unavailable host operations and unknown call
targets. Preserve the encoding and unit of each source range. Convert
half-open UTF-8 byte spans using the exact source that produced them.

### When can the change be applied?

Construct the proposed files together in memory. Check all affected entries
against the same replacements in each intended profile. Compare changed
bindings, inferred contracts and dependencies as required by the operation.
A newly reached module can matter as much as a changed line.

Before writing, detect overlapping edits and changes to original text,
unedited dependencies, the build plan or the selected SDK. Reject or repeat
validation if the evidence is stale. A preview needs no filesystem changes.
A client applying several files must specify what readers can see and how
to recover if a write fails midway. An in-memory update alone provides no
such guarantee.

### Cost at a use site

For one call, show the parameter access, selected static instance and
ownership transfer established by analysis. Let an explicit inspection
explain which conversion, copy or allocation survives lowering. A source
operation can imply work that an optimizer later removes. Report measured
costs only with the workload and artifact that produced them.

Use recorded build outputs for object reuse, header coverage and PCH hits.
Mark stale or missing records. Opening a Hover or reading a report must
neither start a native build nor grant the editor access to new inputs.
Collect header timings only on explicit request. Estimate the cost of PCH
creation and invalidation as well as the repeated parsing it could avoid.

### Compatibility of a distributed Craft

Package one source library and one library with native adapters. Build an
independent consumer using only the extracted package and a released SDK.
Compare public declarations, access modes, defaults and exported failures.
Replay the consumer after a field rename and a change to a native carrier.
Report source, serialized-data and native-interface compatibility separately.
Keep remote publication outside this experiment.

## Open decisions

### OPEN-01 — Which workflow needs a shared result?

Compare a script resolving a grouped diagnostic with a cross-file review
such as narrowing visibility. Identify the first decision the client cannot
make from current reports. Prefer composition with typed operations when
the needed facts are available. If a fact disappears during publication,
retain it at its source only for the consumer that needs it.

### OPEN-02 — How much evidence crosses a process boundary?

Compare an operation-level coverage summary with per-finding causes. Test
whether another client can recognize unknown result versions, unavailable
operations, a truncated reply and failure after partial output. Keep static
output ordered and separate from diagnostics, timings and logs. Define
handling for output bounds and non-UTF-8 bytes if a consumer needs raw
output. Reusing a report must preserve the command's execution obligations.

### OPEN-03 — How long should a client retain analysis?

Compare one-shot commands with an existing analysis session on repeated
queries, changed overlays and failed project refresh. Use identical inputs
and permissions. Include startup, transport, retained memory and recovery
after cancellation. A new public transport needs a consumer that cannot use
the CLI or the typed API.

### OPEN-04 — Which checks permit unattended application?

Define separate requirements for each edit. For a field rename, compare
a preview with a warning about observed names against refusing to apply
until the caller has reviewed external uses. Specify who verifies source
preconditions, publishes changes and handles interruption. Test the case
where two independently valid edits conflict when combined.

Try a serializer that names a field through a checked declaration and keeps
its external key as an explicit string. After a rename, verify that the
selector follows the declaration while the wire key stays unchanged.
Compare an omitted field, a default and a versioned alias. Reject duplicate
keys, an inaccessible field and a selector from a different record. Prefer
a library policy over new annotation syntax when the same rules suffice.

### OPEN-05 — Which repeated work merits reuse?

Measure discovery, parsing, semantic analysis, indexing and serialization
separately. Compare retaining a session with more precise invalidation
only where repeated analysis dominates. Preserve negative lookups, inferred
failures, generics, constants, source locations and execution permissions.
Use a fresh analysis of the same revision as the reference.

## Deferred work

- **DEFER-01** Reconsider a query language or rule extensions when several
  useful policies cannot be composed from typed operations.
- **DEFER-02** Revisit broader repairs one operation at a time. A Take-to-Read
  change needs evidence about borrowers, callers and public signatures.
  Deadlock repair needs a model of waits and unknown native behavior.
- **DEFER-03** Consider shared caches or parallel workers after repeated
  compatible requests demonstrate a local bottleneck large enough to pay
  for validation, coordination and storage.

## Validation

Exercise declaration-only files, warnings, aliases, shadowing, multibyte
ranges, incomplete code, unopened dependents, reflected names, native calls
and changed project selections. Compare an editor overlay with the same
bytes on disk. Try a stale revision, a failed refresh, a malformed input,
a cancelled request and a repair followed by undo. Check both what the
client reports and which writes it refuses.

Measure cold and warm checks, project refresh and edits separately on real
projects and overlapping dependency graphs. Include unrelated body changes,
inferred or exported contract changes and failed lookups that later resolve.
Report latency distributions, work by stage, CPU time, peak memory and memory
held by old snapshots. Discard gains that disappear with equal coverage,
change observable effects or fall within measurement noise.
