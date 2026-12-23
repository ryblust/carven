# Constants and compile-time computation

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/language/constants.md)

Use `const` when you need a value during compilation, for example to set an array length. Save a complete example as `main.cv` and run `carven check main.cv` to evaluate its compile-time code. If it also has executable statements at the top level, run them with `carven run main.cv`.

## Execution stages

Static evaluation happens during compilation. Runtime code executes in the
interpreter or in the native program. A `const fn` can run in either stage.
Constant initializers and `const { ... }` blocks run at compile time.
A [`const test`](entry-testing.md) runs at compile time when selected for testing.

`const if` and `const match` select a branch at compile time. `const for`
expands iterations. The remaining statements run in the enclosing body's
stage. A constant retains its computed value for later use. This is called
freezing. For example, a `String` keeps its type and its bytes without
rerunning the initializer.

## Constant declarations

A top-level `const` creates a module-scope name for one typed constant. Use a bare declaration for constants shared within the project and `private` for a module-local helper. The `export` declaration below illustrates a public Craft API consumed from another Craft:

```carven
private const radix = 10;
const retry_limit: i32 = 3;
export const protocol_version: u32 = 1;
```

Private and bare module constants may infer a unique concrete type or state it
explicitly. An exported constant must state its type; a literal suffix in the
initializer is not a declaration annotation. Omitting that type produces
an error for the missing annotation. The annotation supplies the initializer's expected
type and uses ordinary compatibility rules. The target must be a named
identifier, so top-level `const _ = ...;` is invalid.

Module constants initialize in dependency order. Forward references are
allowed. Cycles are errors. Each use reads the same value. A module
constant has Read access only and introduces no runtime binding, source address,
or linkage. A frozen view's contents have program-lifetime backing storage; that storage
does not give the source declaration an identity.

## Constant expression scope

Carven evaluates `const` initializers and array extents during semantic analysis.
They use ordinary expression typing, scopes, access rules, and control flow.
`if`, `match`, and `try` may directly produce their values:

```carven
const compact = true;
const width = if compact { 4usize } else { 8usize };
const table: [i32; if compact { 2usize } else { 4usize }] = [0, 0];
```

Every branch receives name, type, access, and failure checks. Branch results must have compatible types. Selecting one branch cannot select a different result type. Execution evaluates only the selected path. Branch-local bindings
and loops have their ordinary scope and lifetime. `try` can recover a source
failure before the root completes. An array extent must complete with a
nonnegative integer; a constant initializer must complete with a value that can
be frozen.

Freezing preserves the completed result's type, including owning `String` and
`Vector<T>` values and aggregate components. Unit results freeze as `void`.
Local and module constant declarations exist only in the static stage; their
later uses denote the normalized value without creating a runtime binding or
lambda capture. Retained owners and their projections have immutable
program-lifetime backing, including constants declared inside functions.
Ordinary mutable copies have their own lifetime.

A body-local `const` executes where it stands in the static stage: once for
each selected instance or expanded occurrence, and not at all in an unselected
`const if` or `const match` arm or an empty `const for`.

The compiler checks types in every branch before execution. An array
extent, C++ construction type query, or separately constructed body that names
a local constant requires an admitted value independent of unbound static
parameters. These dependency queries cannot sample a host clock, read input, or
perform waiting, including through a source wrapper. They may construct
configuration or cold values without executing their host operation. This
restriction prevents type formation from repeating or prematurely performing
the local declaration's host work.

A completed module constant may supply a type dependency. When a value depends
on host state and also determines a type, compute the value in a module `const`
declaration and use that frozen result. A local `const` that needs a new host
observation can execute at its ordinary static-stage position, but type formation
cannot pre-read it. Constant value formation and type validity retain their
ordinary rules.

Ordinary conditions follow the [control-flow analysis rules](control.md), even when their values are known. [`const if` and `const match`](functions.md) select specialization explicitly.

Integer calculations and casts use the [numeric rules](types.md). An operation reached during required static execution reports a compilation diagnostic for division by zero or an invalid shift. Floating calculations use the compiler host's floating environment. A known runtime result does not make an ordinary function call admissible in a static root; its target must have `const fn` capability.

## Constant blocks

`const { ... }` executes a statement block during compilation. An optional
string after `const` labels diagnostics, as in `const "prepare table" { ... }`.
The label is not a declared symbol and need not be unique. A block may appear
at module scope or wherever a block accepts statements:

```carven
const {
    var total = 0;
    for index in 0..10 {
        total += index;
    }
    println(total);
}

fn resize(const width: i32) {
    const for lane in 0..3 {
        const {
            assert(width > 0);
            println(f"lane {lane} of width {width}");
        }
    }
}
```

A module block runs once. A block in a function, lambda or selected test
runs once per selected instance or expanded occurrence. A discarded
`const if` or `const match` arm and an empty `const for` skip such blocks.
An ordinary loop or branch has no effect on how many times they run.
A concrete function with no static parameters can run its blocks even
when the program never calls it. [Type blocks](aggregates.md) have separate
rules for checking and printing.

Blocks use the shared static-execution type and operation rules, including mutable locals, control flow, aggregates, text, `const fn` calls, and failure recovery. Type checking, ownership, and lifetime validation still apply. The Carven executor can invoke native operations only through typed bindings explicitly provided by its host; it does not compile or load C++ provider bodies. Native default construction remains unsupported.

A block has its own lexical scope. It can access enclosing static bindings, including static parameters and static iteration indices. A nested block follows the same rule. In both `const` blocks and `const test` use ordinary `let`, `var`, `if` and `for` for computations. A local `let` can guide an ordinary branch. Use a static binding when the value must select an instance or determine a type.

A local `const` initializer runs during preparation even inside an ordinary `if false`. To skip that initializer, use `const if false`. An unselected static branch retains independent checks, including a known negative array extent such as `1 - 2`. It does not run an initializer to discover a division by zero.

The [token tutorial](../learn/tokens.md) computes a pure value that can be previewed at its use. Reading an external file requires permission from the executing host. Relative paths depend on the host working directory. A result can be reused only while its observed inputs still match. An editor can omit a preview when those inputs are unavailable.

A block is not a callable: `return` cannot leave it, and `break` or `continue`
reach only loops inside it. Blocks in one body execute in source order with its
local constants. Execution order between bodies and module-scope blocks is
unspecified. Imports resolve declarations and immutable values; they do not
establish initialization ordering between blocks. Output and diagnostics are
visible to the compiler's caller and cannot be read back by another block.

Explicit `?` propagates a fallible call to the block's execution boundary.
Escaping failures, execution errors and exhausted budgets are compilation errors.
Completed output remains observable if execution or later validation fails.

`check`, `require`, and `fail` need a test: a block in a test body reports to
that test during compilation. A block elsewhere rejects them. Program
blocks run even during `carven check`. A block inside a test runs only if
the test is selected. Blocks produce no runtime code or test entries.

## `const fn`

The constant initializer, const block, or const test that starts one compile-time evaluation is called its static root. Calls made during that evaluation share the root's limits. Executor admission means the operations are supported during compilation; freezing means the completed result can be retained afterwards. They are separate checks.

Static roots can call named Carven functions declared `const fn` and lambdas
whose bodies satisfy static execution requirements. This applies in local and
module constant initializers, array extents, `const` blocks, and static tests.
Arguments follow the declared type and access rules. Every function body undergoes
ordinary type, effect, ownership, and lifetime validation. A `const fn` can also run
at runtime; a runtime call remains
an ordinary call even when all arguments happen to be known.

A `const fn` can modify local state and perform supported host effects, including input, printing, clock queries, and waiting. A static root uses the compiler host's resources; an ordinary runtime call uses the program's resources. Declaring the function performs no execution.

In a function body, a `const name: T` parameter requires a static input. Running the enclosing function at compile time leaves its ordinary parameters and local `let` or `var` bindings ordinary. Direct calls in a `const` block or `const test` can also supply values computed in that block. See [static parameters](functions.md).

Each `const fn` definition checks its semantically reachable operations for
executor capability. Reachable named source calls must select a
known `const fn`. Known lambda bodies are checked recursively under the same
rules. An unknown callable-view parameter does not establish static capability.
Unsupported operations or unproven callees produce an admission error at the
definition.
Operations after an unconditional return still receive ordinary semantic checks
but need no executor capability. Paths
selected by call arguments remain part of the definition's capability check.

A static root can call a parameterized `const fn` once its type and failure-set
arguments close to concrete contracts. Inferred contracts complete their
transitive declaration dependencies before execution; an unfinished failure set
is not an empty set. A local `const` initializer can depend on a generic parameter.
Here `fields` is evaluated when `T` is known to be `Pair`.

```carven run
import std::meta using meta;

struct Pair { x: i32, y: i32 }

const fn count<T>() -> usize {
    const fields = meta<T>().fields.length();
    return fields;
}

const n = count<Pair>();
println(n); // 2
```

Execution checks budgets and dynamic errors; completion checks whether the result can freeze. Calls within one static root share its budgets. Completed host effects remain observable after a later failure. The budgets bound execution steps and construction work, but impose no elapsed-time limit on input or waiting.

Cold input and time operations retain arguments at construction. Awaiting or starting an operation performs its read or wait. A cold operation is local execution state and cannot freeze as a module constant. See [async operations](async.md), [time](../standard/async.md), and [input and output](../standard/io.md) for the admitted host operations and their failure contracts.

```carven run
const fn label(count: i32) -> String {
    var result = String {};
    for index in 0..count {
        result.append_format(f"{index:02}");
    }
    return result;
}

const name: String = label(3);
const view: str = name;
println(view); // 000102
```

### Admitted operations

The following operations can execute in a static root, subject to their ordinary type, access, failure, and lifetime rules:

| Values or control                           | Supported work                                                                                                                                                                  |
| ------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| Scalars and unit                            | Arithmetic, comparisons, logical operations, casts, and `void` values in parameters, results, and aggregates                                                                    |
| Control flow                                | `if`, `match`, `while`, C-style and iteration loops, `return`, `break`, and `continue`; recursion within the execution budget                                                   |
| Structs, classes, tuples, enums, and arrays | Construction, field or element access, admitted mutation, copying, whole-owner Take, parameters, and results; equality where the type supports it                               |
| `Vector<T>`                                 | Literal and empty construction, copying from slices, indexing, iteration, whole-owner Take, slicing, `push`, `append`, `remove`, `clear`, capacity construction, queries, and reservation |
| Text                                        | Owning construction, `as_str`, byte and character views, byte indexing and byte/character iteration, `append`, `append_format`, `push`, `clear`, and supported interpolation    |
| Slices                                      | Queries, indexing, subslicing, iteration, and borrowing live array or Vector backing                                                                                            |
| SIMD                                        | Operations admitted by the [SIMD execution contracts](../standard/collections.md)                                                                                                         |
| Calls                                       | Known `const fn` targets, their local bindings, statically admitted lambdas, and admitted built-in operations                                                                   |

Construction evaluates initializers in source order. Empty array literals require an expected element type. Nested fields, elements, and enum payloads must support execution. Class operations retain their private representation permissions and require `const fn` capability. Existing opaque native values can pass through functions and aggregates without invoking a native operation. Reached native calls, member access, and conversions require explicit host bindings; C++ `constexpr` alone does not supply one. Opaque native values cannot freeze as constants.

Read arguments containing array, Vector, or String storage observe their contents after all arguments have evaluated. Other supported values are snapshotted at their argument position. Interpolation holes follow the same order: owning String operands are read after all holes complete, and borrowed views keep their backing protected. See [Read values and aliases](ownership.md) and [formatting](../toolchain/diagnostics.md).

`char::from_u32_unchecked` can execute here, but its operand must be a Unicode scalar. Surrogates and values above U+10FFFF produce an evaluation error when reached.

### Pointers and callable views

Local pointer creation, Read and Write calls, and dereference of live local targets are supported. The evaluator tracks local object lifetimes across calls and scopes. Dereferencing after a target's scope ends or after Take produces an evaluation error; assigning new storage to a Taken owner does not revive the old address. Assignment to a live owner preserves its identity. Non-null local pointers cannot freeze as constant results.

Erased pointer formatting produces `const@nonnull` or `const@null`. These strings can freeze as ordinary text. Non-null erased pointers, including erased C string pointers, remain local execution values.

Static and interpreted execution support closure owners, value and Write captures, callable views, and failure widening. Copies retain value snapshots and Write aliases; widened views borrow their source storage and observe later rebinding. Array adaptation applies elementwise. Calls select a closure's object before arguments; every capture use reads the object's current value or Write target. Closure owners and views remain local to execution and cannot freeze, while their completed invocation results follow ordinary constant-value rules.

Standard filesystem, process, and compiler operations marked `const fn` execute through the compiler host. They observe its working directory and environment and perform effects in the selected stage. Native handles and intermediate results stay local to execution and cannot freeze. Analysis that permits host effects records them as uncacheable; type dependency queries reject host observations.

## Compile-time failure contracts

Typed failure contracts use the ordinary language rules during static execution:
`throw` creates a typed payload, `?` propagates it, and `try/catch` matches its type
and payload. Guards, alternatives, nested recovery and `rethrow` work with the
same execution machinery as calls and control flow. Catch bindings and the original failure follow the [ordinary payload access and lifetime rules](failures.md). Failure payloads can contain owning text and supported aggregates.

At a `const` initializer or array extent, `fallible()?` explicitly
propagates to the evaluation entry: a successful result can form the constant;
an escaping failure produces a diagnostic at its throw site with call context.
An unmarked fallible call remains invalid even when it succeeds during evaluation,
and `?` on a failure-free expression remains invalid. Inferred contracts are
validated by the same failure solver as ordinary bodies. `const test` retains its
static rule that no typed failure may escape the test. Evaluator errors, exhausted
budgets and failed test assertions cannot be caught as typed failures.

## Constant results and storage

Freezing preserves nominal identity, field types, array extents, tuple arity and nesting, and owning String and Vector components. A completed Vector retains its contents and capacity. Copying a retained owner creates independent storage under the ordinary ownership rules.

A constant initializer can retain a borrowed `str` or character view while its
backing remains alive. The completed view keeps its type and selected UTF-8
contents in immutable program-lifetime storage:

```carven
const letters = String::from_str("aé我").chars;
```

Ordinary borrowed views follow their source lifetime; a view into a function's
ordinary local owner cannot escape that function. Freezing requires live backing
when the initializer completes.

A constant initializer can retain a completed array or Vector as `[T]`,
using an explicit annotation or `slice()`:

```carven
const table: [i32] = [2, 4, 6];
const middle = table.slice(1, 3);
const count = middle.length();
fn table_view() -> [i32] => table;
```

The elements have program-lifetime backing storage, so these views can be copied, stored,
and returned independently of the scope containing their constant declaration.
The declaration and its backing have no source-level address identity; native
code must not rely on different uses or generated artifacts sharing an address.
Empty slices retain their element type. Indexing and half-open subslicing are
checked during static execution; invalid evaluated bounds produce a diagnostic.

Elements must be admitted during static execution and freeze without changing
their declared type. Element types are preserved:
`[Entry; N]` becomes `[Entry]`, and `[[i32; 2]; N]` becomes `[[i32; 2]]`.
Struct fields keep their declared types. There is no recursive conversion of
owning fields or nested arrays to views. Slice comparison remains unsupported.

Array and Vector results of static function calls can reach this initializer
boundary.
During static execution, slice parameters, locals, indexing, and subslicing
borrow live backing storage. Copies and chained slices retain that backing
relationship; they do not extend its lifetime. A completed static root freezes
the selected elements into immutable program-lifetime backing before releasing the
evaluation storage.
Ordinary runtime array/Vector-to-slice conversions still borrow their source storage;
known contents alone do not extend that storage's lifetime.

Retaining an array or constructing a constant subslice counts element references toward the [execution budgets](#execution-budgets).

## Execution budgets

Calls made while evaluating a static root share that root's execution budget. Budget exhaustion stops the evaluation. A suspended operation also needs a way to make progress. If all remaining work waits on a producer that cannot run, adding more steps cannot resolve the wait.

For example, static tasks can exchange bytes over a memory channel when a matching task supplies the missing read or write. Waiting for a host resource additionally requires that host operation to be available and authorized.
