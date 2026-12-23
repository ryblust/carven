# Documentation comments

**Status** · Exploration

## Summary

Hover and `carven doc` can show adjacent line comments. The public declaration
inventory used by `scripts/docs/reference.cv` supplies signatures and source locations.
Decide how a reference generator should obtain the same explanation, including
when it runs without access to the original source files.

## Design

Use a declaration with a condition that its signature cannot express.

```carven
// Counts the input bytes plus one byte for the LF this writer appends.
export fn line_size(text: str) -> usize => text.byte_length() + 1usize;
```

The [source description reader](../src/semantic/observation/description.cv)
collects consecutive `//` lines immediately above the declaration at the
same indentation. It also accepts a third slash. A blank line separates an
implementation note from the description. Start with that rule and compare
the explanation for the same declaration in all three consumers.

Keep authorship and presentation separate. Bind the comment to its declaration
in the source snapshot. An import alias should lead to the original text.
Tools choose formatting and navigation. Missing or malformed documentation
must leave language validity, static execution and generated behavior unchanged.

## Open decisions

### OPEN-04 — What must an artifact carry?

Compare including text in the public inventory with looking it up on demand
from the same SDK. Measure the size of the full symbol index, lookup cost
and behavior after relocating the SDK or removing sources. A consumer of
generated C++ headers would also need a rule for declarations with no
one-to-one C++ counterpart. Select the smallest interface that meets an
identified consumer's requirements.

### OPEN-01 — Which comments describe a module or declaration?

A leading comment before the first declaration could describe the file or
that declaration. Compare the adjacency rule with explicit module and item
markers such as `//!` and `///`. Check existing uses before assigning special
meaning to either spelling. Consider a block form or attribute only if line
comments cannot represent a needed case. Recognition should require only
syntax and source text.

### OPEN-02 — Who resolves attachment?

Compare the current lookup from a declaration's start with retaining ranges
during parsing or attaching them in a separate syntax pass. Include fields,
enum cases, methods, modifiers, consecutive groups and incomplete declarations.
Decide whether detached or ambiguous explicit comments warrant a tooling
diagnostic. Preserve the original span for any such finding. Compiler-provided
declarations need a known source of documentation or an explicit absence.

### OPEN-03 — Which markup is shared?

Compare plain text and Markdown on parameter descriptions, failures, examples
and links. Keep rendering in the consumer. Add structured tags or resolved
references only for a task that needs their meaning, such as diagnosing a
link to a renamed field. Specify how literal markup survives each output format.

## Validation

- Compare offline lookup, Hover and generated output for the same SDK,
  including cross-module aliases, same-named members and built-in declarations.
- Exercise blank lines, indentation, mixed comment styles, attributes if
  selected, CRLF, non-ASCII text, malformed items and comments at end of file.
  Formatting must preserve which declaration receives the text.
- Edit only a comment, then undo the edit. Verify that each consumer sees the
  right revision, repeated generation is stable and execution is unchanged.
