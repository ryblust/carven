# Carven roadmap

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/development/roadmap.md)

The roadmap covers release builds, everyday programming and performance. Use the
[design principles](principles.md) to compare approaches and the
[testing guide](testing.md) to measure changes.

## Learning and everyday programming

Give a learner a task and an empty file. Record the first expression they
try and the point where they first need help. Use that evidence to decide
whether to rename an operation, improve a diagnostic or add an operation.

| Task | What to improve | How to evaluate it |
| --- | --- | --- |
| Classify text | Make byte counts, scalar iteration and storage estimates easy to distinguish | Compare ASCII and multibyte input. Find the operations through completion and their units through Hover |
| Convert a temperature | Explain the result of literal typing, division and explicit conversions | Compare a literal with a named integer and verify the suggested conversion |
| Count words | Evaluate borrowed lookups and updating a missing map entry in one pass | Count probes, copies and allocations on hits, misses and growth |
| Process a stream | Simplify decoding, buffering, cancellation and failure handling | Split a multibyte character across chunks and check limits, cancellation and reported causes |
| Explore a generic call | Show a selected branch, reflected field or static result at the use site | Introduce an unrelated error and undo it. Show results that remain valid and remove those that no longer apply |

Prefer library operations when existing language features suffice. For new
compiler support, identify the required semantic fact, such as the storage
location or type of a field. Check existing callers, update examples and
verify the editing experience while the expression is incomplete.

## Reading and running the same example

Connect offline API lookup, the editor, generated reference pages and the
browser Playground to shared declaration information. Start with the
[token tutorial](../learn/tokens.md). Check that imports, parameter access,
results and failures agree. Keep explanations readable without running code.
Use live examples to show how changing one input affects static evaluation,
generated C++ or a running application.

## Performance and generated C++

| Area | Priority | Evidence to collect |
| --- | --- | --- |
| Native programs | Reduce the cost of parsing, value construction, storage and bounds checks | Compare typed decoding, tree traversal and failures against specialized C++ libraries such as Glaze. Track time, memory and code size |
| Interpreter | Reduce ordinary call and recursion costs | Compare with Lua on equivalent operations and real scripts. Separate startup, preparation, execution and I/O. Preserve diagnostics, budgets and cleanup |
| Development builds | Reuse unaffected declarations, modules and objects | Measure cold, unchanged and edited builds separately. Trace a change from the source to the objects rebuilt |
| Generated C++ | Preserve readable names and direct control flow | Step through a lookup, a failure path and a field projection. Justify temporaries by evaluation order, lifetime, ownership or reuse |

Compare complete programs with the same observable behavior. Publish the
workload, machine, toolchain and measurement boundary with each comparison.
Track build cost alongside the runtime improvement.

## Delivery order

1. **Reproduce a release.** Start with the published SDK on macOS arm64,
   Linux x86-64 with glibc and Windows x86-64. Check a clean bootstrap,
   installation and relocation. Compare rebuilds in different paths for
   [reproducibility](../../proposals/compiler-optimization.md#rebuild-after-relocation).
   Exercise CMake and Xmake with each entry
   style. Keep the [C++ seed](README.md#start-from-c-sources) for machines
   without a compatible compiler. Verify a new host before claiming support.
2. **Make everyday work easier.** Start with the tasks above. Test partial
   input and unrelated errors in the editor. Use the same declarations for
   Hover, command help and reference pages. In the Playground, try a
   [replay](../../proposals/live-replay.md) that finds the first difference
   between two versions of a movement rule.
3. **Remove measured costs.** Trace a small call, a container allocation and
   an incremental edit through the existing execution and generation plans.
   Share a fact when two consumers need the same answer. Require a concrete
   case that these plans cannot express before adding a new intermediate
   representation. Compare [profile-guided builds](../../proposals/release-pgo.md)
   with the ordinary release separately on each host after CI is reproducible.

## When to extend the language

Try writing the library call in a real program before extending the language. Try a
comparison function for mixed keys and a static selection for generic
decoding. Measure the copying, borrowing and failure behavior of a pipeline
before selecting a lazy view or a generator. The [proposals](../../proposals/README.md)
identify the remaining tradeoffs. Include repository-wide migration,
diagnostics, editor support and examples in the acceptance criteria.
