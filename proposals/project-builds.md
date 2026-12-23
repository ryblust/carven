# Project declaration freshness and generated inputs

**Status** · Draft

## Summary

A build script can select different targets depending on a file, an
environment variable or the active toolchain. Define when a long-lived
client must refresh that selection and when it can only offer an explicit
reload. Publication of generated application inputs is a separate decision.

## Context

[Project queries](../src/driver/query.cv) can report observed files, directory
listings, missing paths, other path checks and a completeness flag, including
on failure. The [workspace](../tools/workspace/project.cv) uses these inputs
and loaded scripts to track changes. A filesystem watch alone cannot tell a
running editor that its next query should inherit a different environment.

## Design

Use a script that reads a setting to choose one of two configuration files.
The first file may be absent. Creating it can change the target list. Changing
the setting can make the second file relevant and the first irrelevant.

- Resolve the same plan for the same root, profile, toolchain and inputs as a
  fresh project command. Distinguish changes to target membership from edits
  to a file already in a target.
- Associate a selection and its dependencies with one query revision. If the
  query fails, report the failure and retain enough information to notice a
  repair. Show any older selection only with its original revision.
- Account for changes between observing a path and registering its watch.
  Compare rechecking observations at registration with conservatively
  refreshing after a gap. Preserve coverage while replacing watches.
- Treat `build.cv` as trusted code. Querying a plan does not require compiling
  the application. Script operations outside the plan submission still run.
  An incomplete observation record cannot establish that a script is safe
  to skip or repeat.

## Open decisions

### OPEN-02 — Which changes trigger a new query?

| Input | Choice to test |
| --- | --- |
| File or directory outside the workspace | Compare client watches, explicit rechecks and reload when the editor cannot observe the path |
| Environment | Decide whose environment applies. Compare an explicit reload with supplying a new environment to a new query process |
| Toolchain | Determine which compiler, SDK and provider changes invalidate the plan even if the project files are untouched |
| Incomplete observations | Define the fallback when registration fails, a path cannot be resolved or the script reads an untracked input |

For each choice, state what the client can detect, when it reports a stale
selection and how the user can obtain a fresh result. For environment inputs,
compare the distinctions observable by the script, including absent and empty
values where supported. Avoid publishing unrelated environment contents.

## Deferred work

### DEFER-03 — Tracked generated inputs

Revisit when a project needs selective reruns or protection against partial
generation. Scripts can already invoke tools and write files. A reusable
generator would need to identify its inputs, tool, host, target, outputs
and the effects that must run each time.

The build entry must be analyzable without first creating its own inputs.
Reject cycles through generated files. Stage outputs privately, define which
generator owns each path and retire obsolete outputs on successful publication.
Specify what readers see after failure or interruption. Consider a task graph
only if a concrete workflow needs coordination between generators.

## Validation

Compare the refreshed target list, source membership and failure state with
a fresh query against the same inputs. Cover an indirect script edit, both
branches of the configuration example, missing and unreadable files, parent
directory renames, watch refusal, environment changes and SDK replacement.
Run before the first build and with invalid application code. Check that
the query itself produces no application objects or executables.

For a generator experiment, compare unchanged and edited runs with a clean
build. Interrupt publication, remove an output from the declaration and
test a generator that depends on its own output.
