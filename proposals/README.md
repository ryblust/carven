# Proposals

Use the [documentation](../docs/README.md) to learn current behavior.
The [roadmap](../docs/development/roadmap.md) sets priorities. Each proposal
below owns an open decision and the evidence needed to resolve it.

## Find a decision

| Language and libraries | Question |
| --- | --- |
| [Generic boundaries](generic-extensions.md) | When do concrete native wrappers or value-dependent types need more language support? |
| [Mixed equality](mixed-equality.md) | When should a library query whether two different types can be compared? |
| [Lazy sequence views](lazy-views.md) | When can consumers request elements lazily while preserving access and evaluation order? |
| [Generators](generators.md) | What state survives suspension and how does early exit release it? |
| [Dynamic values](dynamic-values.md) | Which operations can a caller retain when the concrete type is hidden? |
| [Dynamic ownership](dynamic-ownership.md) | How should a program own resources and choose an allocation policy? |
| [Structured async](structured-async.md) | How should a runtime-sized group of operations finish or cancel? |
| [Concurrency](concurrency.md) | What can cross a thread boundary beyond the checked parallel operations? |

| Compiler and execution | Question |
| --- | --- |
| [Compiler optimization](compiler-optimization.md) | Which checked facts remove work in the interpreter, build or generated C++? |
| [Storage selection](storage-selection.md) | When can ordinary containers avoid allocations? |
| [Data representation](data-representation.md) | Where may internal layout change while preserving native boundaries? |
| [Constructing values](uninitialized-storage.md) | How can partial construction transfer ownership and clean up on failure? |
| [Static execution](semantic-execution.md) | Which address observations can survive evaluation? |
| [Project builds](project-builds.md) | Which external changes invalidate an existing plan? |
| [Release PGO](release-pgo.md) | Does training the compiler pay for itself on a given host? |

| Editing and learning | Question |
| --- | --- |
| [Frontend analysis](frontend-analysis.md) | Which facts can survive an incomplete edit or an interrupted query? |
| [Semantic tooling](semantic-tooling.md) | Which configurations and files have been checked before a change is applied? |
| [Documentation comments](doc-comments.md) | How can tools share the explanation attached to a declaration? |
| [Live replay](live-replay.md) | Which input first makes two versions of an example behave differently? |

## Maintain a proposal

Start with the [template](TEMPLATE.md). Use only sections that clarify the
decision. Keep related alternatives and counterexamples together. Identify
the consumer of each new abstraction and compare it with ordinary library
code. Record the scope of an experiment separately from the proposed rule.

An **exploration** asks a question. A **draft** describes a candidate.
**Accepted** identifies a selected design. **Deferred** work needs a reason
to resume. Describe implementation progress only for a defined scope.

Move shipped behavior to the reference and its examples. Preserve unresolved
issues with their acceptance criteria. Remove a proposal once all decisions
are covered and update inbound links. Keep historical results only when they
change the next experiment.
