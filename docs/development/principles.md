# Design principles

A design should make clear what the programmer decides, what the compiler
can determine and how to verify the result. Start with a real programming
task when designing or reviewing Carven’s language, libraries, tools and
implementations.

## Language design

### Intent over mechanism

Express access at bindings and uses, independently of the value type.
Let authors specify ownership transfer, captures, and failure handling.
Keep the point of transfer clear from the source and the applicable contract.
Last use alone never authorizes a transfer. Derive construction, storage,
and control flow from those choices. Expose representation choices when
they affect behavior or caller obligations.

Define the inputs, precedence, defaults, stopping conditions, and conflicts
for each inference rule. Changes to ownership, mutable access, captures,
failure handling, or retained lifetimes require an explicit source form or a
rule of the enclosing construct.

Let local context determine a numeric literal's type before arithmetic.
Preserve the types of established values. Specify where rounding can occur
and leave the choice of acceptable precision to the caller.

Keep declared commitments stable as implementations and callers change.
Finding no external uses can justify a suggestion to narrow visibility.
The author decides which callers a declaration admits.

### Local reasoning and discoverability

A reader should be able to tell what a call means and what it requires
from the surrounding declaration, its imports and the contracts it uses. Help programmers discover operations
and verify their use as they write. Evaluate common tasks from the first
keystroke through the first successful run, including recovery from mistakes.
Show the facts needed at the point of use, even when an unrelated error
interrupts analysis. Derive interactive guidance and reference material
from the same contracts. Use prose for guarantees and tradeoffs the
declaration leaves unstated.

Let readers trace decisions to their inputs and inspect implementation
details on demand. Preserve the source operation and its arguments for
generated declarations.

When an author means a particular declaration, let them refer to it directly.
Preserve that binding through checking, navigation, and renaming. Use text
when the name itself is data, as with a key in an external format.

Review an implicit rule from the use site. Check which other declarations
must be read, whether an unrelated edit can change the binding, and how a
reader can find the responsible source when the choice is unclear.

### Make efficient abstractions easy to use

Use the same programming model to call, customize, and implement an
abstraction, even when these tasks differ in complexity.

Library authors state and check each requirement at the operation that needs it. Derive
defaults from type information when the contract permits. Keep data
declarations independent of their consumers. Express domain choices through
ordinary functions. Two consumers of the same record may select different
fields to identify it.

Compare how much specialized knowledge and manual coordination each design
requires to obtain the same performance and guarantees. Account for the work
of writing, verifying, and changing the code. Let the compiler derive facts
that programmers would otherwise have to repeat or keep in sync.

Make the costs of an abstraction easy to investigate from its use site.
Show which choices cause specialization, allocation, copying, or repeated
work. Distinguish work required by the contract from work introduced by
the implementation. Identify shared costs and limits on attribution.

Let the toolchain choose among implementations that preserve observable
behavior. Where layout is flexible, derive field order from types and
alignment as fields change. Make required resource bounds explicit in the
contract and enforce them even when optional optimizations are disabled.

### Metaprogramming is still programming

Expose established static facts on demand through typed queries. Let programs
use them directly without constructing placeholder values or reconstructing
identities from text. Apply the same rules to a query and the operation it
describes. Check access and transfer permissions at each use. Define and
verify library requirements with ordinary functions, control flow, and tests.
Keep access, ownership, and failure rules consistent across stages.

Identify the decisions available at each stage. A configuration reader can
select a parser for each field from its declared type at compile time, then
match incoming names to fields at runtime.

Library authors declare the requirements of their interfaces. Enforce each
requirement where the interface is used, without requiring callers to repeat
it. A container's key constraint applies even to an empty container.

Static control flow selects the operations in each instance. The compiler
checks each operation against its own requirements, however the selection
is expressed. Check what is known at the definition and defer only what
depends on missing inputs. Test valid and invalid uses, including when
diagnostics appear and where they point.

### Practical safety

Specify valid uses, checked conditions, and caller obligations for each
operation. Check statically where facts suffice and at runtime where required.
Weigh the errors prevented against complexity for users, execution costs,
and integration costs.

State what each check proves and assumes. A non-null check establishes an
address condition. The external owner establishes object liveness. Diagnose
violations at the responsible boundary and distinguish recoverable failure
from termination.

Authors choose algorithms and validate functional behavior through tests and
operation-specific checks. Callers satisfy API preconditions and external
validity requirements. Applications decide how to recover.

Test observable outcomes directly, including the state after recovery.
When a contract requires rejection, pair a valid case with a minimal
violation and verify the specific cause. Check exact wording only when
presentation is part of the contract.

### Typed failure contracts

Use one model for successful results and possible failures in functions and
callbacks. Preserve failure types and payloads through composition. Make
propagation, recovery, and translation visible in source.

Infer omitted failure sets from the bodies of private helpers and lambdas.
Infer failures for implicit entries from their statements.
An imported C++ function with no declared failures has an empty failure set.

Require an explicit contract when failures escape a function shared across
modules, a published native interface, or an explicit program entry.
This applies even when the source name is private.
If all failures are handled locally, the contract is optional. Tests
must handle all failures and cannot declare a failure contract.

Check the body against the declared upper bound. Callers rely on the declared
set even when the current body produces fewer failures. Each published
failure type must be visible to the contract's audience.

Track which failures each handler consumes and which still propagate. Keep
cancellation and host termination distinct from typed failures. Preserve
evaluation order, ownership, and cleanup on every path. Completed effects
remain on failure. Applications define any rollback.

### Simplicity and feature admission

Give each intent a direct expression through composable rules. Require a
meaningful difference in behavior or contract for additional forms. Settle
meaning before syntax and keep tokens, delimiters, and structure consistent
across scopes.

Start with a concrete use that existing forms cannot adequately express.
For metaprogramming, try ordinary functions and static reflection first.
Identify the missing fact, operation, or guarantee. General mechanisms such
as parameter packs and higher-order interfaces need independent uses beyond
reimplementing a builtin. Define extension points for actual consumers,
including admitted uses and diagnostics.

Compare the rules, exceptions, interactions, diagnostics, and costs across
user code, tools, compiler implementation, generated C++, and execution.
As Carven gains new capabilities, use them in its own implementation to
replace special cases and duplicate contracts. Verify behavior and cost.
Judge simplification by clearer responsibilities and fewer interacting rules
and execution paths. Check for changes to admitted programs, observable
behavior, and caller obligations. Record any such change in the language
contract. Keep names and responsibilities aligned as the design evolves.

## Libraries and engineering

### Engineering defaults

Automate mechanical work where the necessary information is available.
Derive generated declarations, definitions, and includes from source
visibility and dependencies. Give projects predictable defaults for source
discovery and module paths.

Enforce language requirements during checking. Use lint for choices that
depend on project policy. For example, a dependency from a core module to
a tool may deserve review even when the import is valid. Explain the
dependency and leave the architectural decision to the project.

When introducing a simpler idiom, assess how tools can help users migrate.
Automate only changes that preserve behavior when applied together. Explain
the tradeoffs when the choice depends on the author's intent.

### Public interfaces

Choose names, defaults, and type-associated operations from common caller
tasks. Group related types, errors, and operations at the shortest module
path that identifies the capability. Require an independent contract or
vocabulary for each public submodule. Isolate optional dependencies at module
boundaries so common uses stay independent of later optimization. Keep public
paths stable across internal reorganizations. Apply these rules to source and
builtin APIs alike.

Organize commands around user goals and their implementations around
shared facts. Use options to adjust the scope, execution, or output of
one task. Keep internal data exchange separate from the public interface.

The declaring module owns the public contract, even when another language
supplies the implementation. Imported names stay local to the importing
module.

Derive public names and header paths from module and declaration identities.
A caller should be able to name a failure from its declaration and keep
referring to it when other failures are added or reordered. Keep generated
ordinals, storage layouts, and build directories out of that identity.

Reserve default visibility for pervasive types and common entry operations,
independently of builtin ownership. Inference and propagation can use types
without binding their names. Explicit names follow ordinary lookup and
import rules.

### Language mechanisms and library composition

Decide separately who declares an API, which semantics the compiler owns,
where the implementation lives, and which environments can execute it.
One capability can use all three components.

| Component | Responsibility |
| --- | --- |
| Standard Craft | Public declarations and reusable source implementations |
| Builtins | Types and operations whose semantics the compiler owns |
| Runtime Craft | Native representations and operations for generated programs |

Prefer source declarations for ordinary data contracts, including domain
errors, result enums, and intervals. Builtins can use these through ordinary
type rules, as in numeric parsing and timeout composition.

Limit the set of builtin types and primitive operations. Give each method
a single declaration on its owning type. Compose existing operations where
possible. When construction requires validation, let the compiler enforce
the invariant by forming the value while the check still holds.

Keep algorithms and policy in library source, including those used by
builtins, when ordinary code can preserve the contract for effects,
recovery, cancellation, and retained resources. Ordinary code can select a field.
The compiler preserves its location and enforces access permissions.
Library code can compose SIMD operations for scanning and decide scheduling
frequency and work budgets. Keep machine operations, system access, and
host completion mechanics at the native boundary. Runtime Craft
provides shared mechanisms. Each Craft owns its external adapters.

When a typed query suffices, let the library act on the result. Introduce
a primitive only for a guarantee that requires compiler knowledge of types,
access, ownership, lifetimes, effects, or execution structure. Provide the
smallest checked operation that preserves that guarantee. Weigh simpler use
and savings in analysis, checks, conversions, storage, or calls against the
cost of compiler support. Apply ordinary type, access, ownership, lifetime,
effect, and failure rules to builtins.

Heterogeneous printing uses known argument types and order. Joining
asynchronous operations combines result and failure types and checks
ownership transfer. Both contracts can be implemented without general
variadic or higher-order machinery. Use the same builtin operation type
for asynchronous calls and builtin composition.

Evaluate scalar and SIMD floating-point operations against their shared
numeric contract, including cases where source can express the calculation.

Apply the same discovery and semantic rules to standard and user modules.
Give each module one canonical identity covering both source and
compiler-provided declarations. Compiler-provided declarations require no
matching source file.

Package each Craft with its native adapters. Keep the semantic core independent
of Craft-specific APIs.

### C++ integration

Support adoption one module at a time. Check that a C++ caller can use the
public headers and that a Carven caller can use an existing native library.
Leave dependency acquisition, additional source selection, and native build
configuration to the build system.

Define source behavior, access, and lifetimes before choosing a native
foundation. Evaluate its maturity, portability, behavior, and performance.
Model native details where language rules depend on them. Select native
implementations and optimizations independently of public API ownership.

Check source visibility where a name is used or exposed. At native calls,
check arguments, access, and known lifetimes against the selected contract.
C++ resolves delegated declarations, types, and operations. Use native
traits for delegated type requirements. External C++ bodies remain outside
Carven analysis.

Assign providers and callers explicit obligations for initialization, cleanup,
storage validity, retained addresses, returned aliases, reentry, failures,
and environment dependencies. Infer only relationships the boundary contract
establishes. Keep native resource management in native types. Handle
recoverable C++ exceptions in the adapter before crossing a boundary where
an escaping exception terminates execution.

## Semantics and execution

### Semantic authority and reuse

Give each semantic fact one authority. Analysis validates and publishes facts
with their owners. Lowering selects representations and runtime operations.
Preserve required checks through execution. Tools and execution environments
use the same published facts and explain their consequences consistently.
When several consumers need the same exception, review the owning contract
and consolidate the decision there.

Let each consumer request the facts its task requires. A declaration outline
can use less information than a body diagnostic. Share identity and validation
rules while allowing different schedules, caches, and resource limits.

Check an operation as soon as the facts it depends on are settled. When
evaluation supplies a missing fact, resume the dependent checks before
publishing the contract. Keep the rules for acceptance independent of
when those facts become available.

Validate each fact against its own dependencies. An incomplete program
can still yield reliable facts for the current snapshot. Before reuse
across snapshots, verify declaration identities and the inputs actually
used, including configuration and unsaved sources. Recompute when validity
is uncertain. Prevent late results from replacing those for a newer snapshot.

Compare incremental results with a fresh analysis of the same inputs. Change
a dependency while leaving its caller untouched, introduce an error, and
undo the change. Verify both the diagnostic and the declaration selected by
navigation, even when the displayed name stays the same.

### Diagnostics and editing

Report the violated contract at the source location where the author can
act. Preserve source identity across generation and execution. Report only
locations supported by evidence. When a native entry can identify an
escaping failure but lacks a call trace, report the source entry.

Keep a rule's stable identity and general explanation with its definition.
Record the evidence for each use where the rule is applied. Make these
facts directly queryable so reports, editors, and reference documentation
can share them as wording evolves.

Keep the affected declaration, location, and suggested action consistent
across presentations. Before applying an edit, verify that its inputs still
match. Recheck the affected contract after the edit.

State the scope and completeness of a search before using its results to
justify an edit. A name can also be observed as data. Check affected external
contracts separately from source bindings.

### One semantic model for all execution environments

For the same inputs and supported operations, verify agreement on values,
evaluation order, effects, access, ownership, lifetimes, and failures across
static execution, interpretation, hosted execution, and native programs.
Test conversions between representations and across host adapters.

Keep data usable independently of the operations a host provides. Each
environment defines its capabilities, permissions, resources, and result
retention. Check requirements at the operation that needs them and report
missing capabilities at the source call. Bind only the operations each
host needs to support. Importing a native declaration or generating its
adapter grants no execution permissions. Keep arbitrary C++ effects outside
semantic execution.

Publish execution facts after static selection. For asynchronous work,
distinguish cold construction, activation, suspension, cancellation acceptance,
and opportunities to stop. Preserve continuation, observation, and cleanup
boundaries when selecting an implementation.

### Static execution

The execution stage determines when code runs. Static declarations specify
which values must be prepared to form the program. Ordinary control flow
governs execution within a stage. Preserve these rules across stages.
Limit stage-specific differences to available inputs, supported operations,
and explicit contracts.

Distinguish a function's ability to run at compile time from the stage
selected for a call. Complete required static execution before emission under
its source contract and resource limits. During static execution, supported
input, clock, wait, and output effects occur on the compiler host. Preserve
the effects of ordinary calls in their execution stage even when all
arguments are known.

Allow ordinary control flow, mutable locals, incremental construction, and
tests or effects that retain no value. Specify which operations are admitted
and which completed values and backing storage can survive temporary
construction. Apply the freezing rules to retained results. Compiler-side
execution may use host code independently of C++ constant-evaluation support.

At the definition, use known types and shapes to check requirements
that are independent of missing values. Apply these checks even in
unselected branches and loops with no iterations, without executing
skipped code or enumerating possible instances.

Distinguish whether an expression is valid, whether evaluation succeeds,
and whether the result meets the requirements of its use. Prediction alone
cannot establish that evaluation occurred. Later uses must respect the
original evaluation order and permissions.

Let the host govern access to external inputs. Record the inputs actually
observed so tools and builds can validate the same result. Check separately
whether the current consumer may disclose it.

Keep output and failures with the evaluation that produces them. Reusing
a result must preserve the timing and frequency of required effects.
Match target behavior and preserve owning construction, storage
observations, and cleanup.

## Implementation and performance

### Zero-overhead abstractions

Compare costs with well-written C++ that provides the same evaluation,
ownership, lifetime and safety guarantees. Match or improve on that baseline. Require
each allocation, indirection, check, dispatch, and use of storage to serve
source behavior. Represent static facts at runtime only when execution
uses them.

Use type, ownership, and lifetime facts to construct successful results and
failure payloads directly in their destination or reuse existing storage.
Elide intermediate objects and moves only when doing so preserves observable
construction, addresses, transfer effects, and cleanup at their established
boundaries.

### Require only what an operation needs

Limit construction, assignment, and invocation requirements to those of the
source operation, including in wrappers and temporary storage. Read access
should not require user-defined copying. Construct directly into destinations
to avoid unnecessary default construction or assignment. Use the applicable
constructor for ownership transfer.

Document extra requirements imposed by an implementation in the relevant
reference section. Update the language contract if the set of accepted
types changes.

### Specialization and optimization

Define program validity and caller obligations through predictable language
rules. Optimizers may use additional facts to reduce cost. Verify that
equivalent expressions with the same contracts and evaluation order remain
equally valid even when only one can be optimized.

Carry facts established by the program across compilation stages. Reuse
the guarantees of a check or a call on paths where it succeeded.

Use optional analysis for a specific implementation choice and give it a
stopping condition. Track which values and paths each fact covers using
structured operations and validated information about types, ownership,
nullability, and failures. Invalidate facts affected by writes or calls.
At joins retain only guarantees shared by all reachable incoming paths.

Choose precomputation, partial preparation, or specialized runtime calls
according to the facts a native operation can use and the work it saves.
Retain the ordinary operation when evidence is insufficient. Verify program
behavior, required checks, and static execution with optional optimizations
disabled.

Dynamic values can have known structure, conversions, or output sizes.
Distinguish exact sizes, upper bounds, and minimum widths when reserving
storage. Respect destination, allocation, and space constraints during
growth. Use access and lifetime facts to choose storage, snapshots, and
argument passing.

### Generate idiomatic C++

Derive nominal type identity, fields, and access rules from source
declarations. Choose C++ representations and layouts that preserve
addressability, source semantics, and exposed native contracts.

Express resolved types, construction, access, and control flow through
ordinary C++ expressions, scopes, functions, and coroutines. Add storage
and control where sequencing, failures, or lifetimes require them. Use
shared runtime operations to keep generated uses small. Leave general
range, loop, and interprocedural optimization and instruction selection
to the C++ compiler.

### Performance evidence

Inspect generated C++ and native code for required work and removable
intermediates. Evaluate readability separately from machine-code performance.
Measure Carven compilation, native compilation, artifact size, and execution
separately. For interactive work, distinguish initial load from time to the
first correct diagnostic after an edit.

State the baseline, workload, and method for each claim. Include input scale,
storage lifetime, reuse, and resource limits where relevant. A kernel benchmark
establishes kernel cost. For whole-operation claims, measure the complete
path including implementation selection and execution. Choose defaults from
representative end-to-end gains, losses, and resource constraints.
