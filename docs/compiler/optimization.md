# How Carven uses semantic facts

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/compiler/optimization.md)

What does it cost to create an async operation and await it later? Follow
one call through the [generated C++](backend.md) and the optimized binary.
Check what the caller can observe at each step. Compare with
handwritten C++ that provides the same checks, lifetimes and failure behavior.

## Follow a stored operation

Save the following as `main.cv` in an empty directory. Keep the line breaks
for the position query.

```carven run
private async fn add(value: i32, const offset: i32) -> i32 {
    return value + offset;
}

async fn main() {
    var input = 40;
    let pending = add(input, 2);
    input = 9;
    println(await pending, input);
}
```

```sh
carven interpret main.cv
carven inspect main.cv --at 7:19 --operations
carven compile --stdout main.cv
carven run --release main.cv
```

Both executions print `42 9`. Three decisions explain the result.

1. **Static selection.** The call supplies `2` for the static parameter.
   The [position query](../toolchain/inspect.md) identifies the instance and
   its static argument. Its operation list covers comparisons, defaults and
   binding copies. An empty list does not tell you how many allocations occurred.
2. **Construction.** Creating the operation saves the current value of `input`, which is `40`.
   Changing `input` afterward must leave that snapshot intact.
3. **Activation.** The body runs when awaited. The backend can emit the
   addition in the caller using the saved input. Look in the generated
   `main` for the snapshot before the assignment and its use afterward.
   A separate definition of the producer can still appear in the output.

Now add `import std::async using yield_once;` at the top and put
`await yield_once();` before the return in `add`. Recheck the output.
The numbers stay the same. The caller now has to preserve the opportunity
for other work to run and the state needed to resume.

## Which boundaries can be combined?

[Stored operation analysis](../../src/backend/lowering/stored.cv) looks for
an immutable local with a single consuming await later in the same region.
[Leaf selection](../../src/backend/lowering/leaf.cv) checks the producer,
including its waits and result. Together these decisions can save a separate
child operation. Neither a particular frame count nor a particular allocation
strategy is part of the source contract.

[Join planning](../../src/backend/lowering/composition.cv) can group eligible
`when_all` inputs when keeping a completed child's storage until the other
children finish has no observable effect. Preserve result order, cancellation
and cleanup. Retain the general path when storage escapes or an effect
cannot be accounted for. Even a synchronous native call can reenter the host
and request a stop. Reusing an earlier stop observation across that call
could miss the request.

## Other sources of cost

| Question | What to inspect | What must hold |
| --- | --- | --- |
| Does a static value need storage? | [Constant planning](../../src/backend/target/constant.cv) tracks roots and shared backing | A view still refers to the correct live owner |
| Does a formatted append need a temporary string? | [Formatting](../../src/backend/cpp/format.cv) uses literal segments, types and width bounds to select writes | Dynamic fields run once, in order. Minimum width and exact length are distinct |
| Can a result go straight to its destination? | [Result delivery](../../src/backend/lowering/delivery.cv) checks the type, producer and use, including failure payloads | Preserve observed addresses, transfer effects and cleanup on each exit |
| Can an interpreter skip dispatch steps? | [Loop execution](../../src/evaluation/execution/loop.cv) handles eligible operations directly | Preserve the execution budget, trace, failure location and resumption point |

A known value alone does not authorize removing its evaluation. A call can
also write to storage, read external input or fail. Required static work
follows the [source rules](../language/constants.md). Optional optimization
must leave ordinary effects in their original execution stage. General
inlining, loop optimization and instruction selection belong to the native
compiler.

## Verify a performance claim

Measure translation, C++ compilation, artifact size and program execution
separately. Run the built executable directly for steady-state timings.
Keep inputs, toolchain, build profile, storage reuse and resource limits
comparable. For asynchronous work, measure immediate completion, delayed
activation and suspension separately. Include failure and cancellation tests
before using a timing result to select an implementation. A reduction in
generated temporaries is evidence about code shape. Confirm any claimed
runtime gain on the complete operation.
