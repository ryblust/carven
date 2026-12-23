# Functions and calls

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/language/functions.md)

Declare a function with `fn` and pass arguments in parentheses. Write each parameter’s type after `:` and the result type after `->`. For a single expression, put `=>` before the expression. In a block, use `return` to return a value.

## Declarations and calls

```carven run
fn subtotal(unit_price: i32, quantity: i32) -> i32 => unit_price * quantity;

fn with_delivery(total: i32) -> i32 {
    return total + 5;
}

println(with_delivery(subtotal(12, 3))); // 41
```

Give each parameter a type, except for a method receiver or the optional argument of [`main`](entry-testing.md). Names must be unique; `_` discards a parameter name and may repeat. Supply one argument per parameter. Each argument must satisfy the parameter’s type and access requirements. Functions do not overload and have no default or variadic parameters.

The callee is evaluated first, then runtime arguments once from left to right. For closure targets and capture observations, see [snapshots at calls](closures.md).

An `async fn` returns an operation whose body starts when awaited or started as a child; see [async operations](async.md). `const fn` permits a function to run during compilation when called from an explicit constant context; ordinary calls still run at runtime.

## Result inference

A function with a body may omit `-> R`. Within a selected instance, the compiler checks each applicable return expression independently. Their result types must agree. The caller's expected type and earlier returns do not supply context to later returns. An explicit result annotation instead supplies the expected type to every return. Native results must have the same Carven type identity; write the result type when compatibility needs C++ resolution.

A body with no return operands infers `void`. Bare `return;` also requires `void`. For any other result type, each path that completes normally must return a value. Return operands that cannot complete normally contribute no result type. Nested callable failure contracts must also agree. A declaration without a body defaults to `void` if its result is omitted.

`=> expression` returns that expression under the same access, lifetime, and failure rules as `return expression;`. A void expression is valid, including `return action();`. Propagating a fallible result requires `?`, as in `return action()?;`. A block's final expression is not an implicit return.

Returning a complete local owner or Take parameter by name transfers ownership implicitly, including in an expression body. When passing a named owner to a Take parameter, write `&&value`. You can pass a fresh temporary directly. Mark explicit Write arguments with `&`. Active borrows must permit the transfer.

## Parameter access

Read lets a function inspect an argument, Write (`&`) lets it change the caller's storage, and Take (`&&`) transfers ownership to the function. Snapshot, borrowing, aliasing, and native parameter rules are defined by [access and ownership](ownership.md).

Function and lambda parameters may use recursive tuple targets, for example
`fn sum((left, right): (i32, i32)) -> i32 => left + right;`. A tuple target
still occupies one parameter position. Access markers apply to the complete
parameter: Read and Write names project its existing storage, while Take names
are independent immutable owners. Names are unique across the entire parameter
list. A static parameter may likewise use a tuple target; lambda targets may
infer their complete type from an expected callable view. Targets match the
parameter type's arity and nesting.

## Recursion and declaration order

Function declarations may refer to later declarations because function identities
and heads are collected before bodies. Expression-body results are completed on
demand before a dependent function reference is used. A cycle that requires an
unfinished result is rejected with an inference cycle; add an
explicit `-> T` to break the signature dependency. Result completion uses
declaration signatures and body inference; operator constraints, constant
branches, and caller context do not resolve a signature cycle.

## Parameterized functions

Use a type parameter when one function should work with more than one value type. In the example below, `T` is the type of the value being transferred; callers can use the same function for an integer, a String, or another admitted type.

Declare type and failure-set parameters after the function name. The compiler checks the body against those parameters, even when the function is unused. A plain name declares a type parameter; `throw E` declares a
failure-set parameter. The two kinds are distinct.

```carven run
fn relay<T>(&&value: T) -> T => value;

let number = 42;
let result = relay(&&number);
println(result); // 42
```

A bound such as `T: is_integer` names a synchronous predicate of the form
`const fn is_integer<T>() -> bool`. It takes one type argument, takes no value
arguments and must declare a Boolean result. No failure can escape. A direct
call returns a Boolean. A signature requires that result to be true.

```carven run
import std::meta using is_integer;

fn identity<T: is_integer>(x: T) -> T => x;

println(identity(7));
println(is_integer<f64>());
```

The output is `7` and `false`. Passing `7.5` to `identity` fails the declared requirement. Generic callers can forward type arguments without repeating a bound. A known false requirement fails when checked. A result that needs unresolved type information waits for an instance. Normal evaluation order and short-circuiting apply.

During a signature check, the predicate and its helpers cannot print or
access the host environment, for example by reading a clock. This also applies
to `const` blocks in a helper, even if another call already prepared it.

A predicate does not grant operations. The compiler checks equality, copying and default construction against the selected types. Arithmetic requires known numeric operands. A predicate such as `is_integer` alone does not enable `x + x` in an open generic body. The compiler checks independent errors such as unresolved names even in unused definitions. See [operation queries](reflection.md) for choosing an implementation.

Named external C++ types may depend on type parameters. Their native
construction, calls, and conversions are checked by C++ after concrete
substitution.
Callable-view signatures can use type and failure-set parameters. Generic calls
infer those arguments from the callable's parameter, result, and failure contracts
under the same bounded inference rules as other types. The resulting callable
view has a concrete signature at each application. Lambda expressions inside a
parameterized function use its type and failure-set arguments in their captures,
parameters, and results. They follow the same definition-time capability rules;
a value capture requires a copyable type at the selected instance.
Lambdas do not declare their own type parameters. Parameterized `import(cpp)` and
`export(cpp)` function declarations are not supported.

Operations can retain type formation requirements. Dereferencing `ptr<T>`, for
example, requires a non-void target. The requirement follows generic forwarding
calls; supplying `void` is rejected even inside an unused generic caller. Native
pointer targets retain the ordinary delegated C++ type contract.

An explicit application such as `relay<i64>(&&value)` supplies every argument
in its declared kind and provides the substituted parameter types as argument
context. A failure-set argument uses `throw`, for example
`consume<i32, throw Error + IO>(&&pending)` or
`consume<i32, throw ()>(&&pending)`. For scalar parameters, omitting the explicit
clause requests bounded inference from the public signature, actual argument
types, and immediate expected result.
It does not inspect the body or previous applications. A whole parameter such as
`Operation<T, throw E>` can infer both its success type and its failure set;
inference does not recover a unique `E` from an ambiguous union such as
`E + Error`. Missing or conflicting evidence requires explicit arguments.
Each actual argument is evaluated once.

An actual type or failure set may depend on an inferred callable contract.
The compiler first completes those declarations, then selects the concrete function instance. It does not treat an unfinished failure set as empty.
This also applies to generic calls in static roots.

`const fn` definitions use the same universal rules. Semantically reachable named
source calls must select known `const fn` targets. Known lambda signatures and
bodies are checked recursively; unknown callable targets fail admission. Static
calls need concrete type and failure-set arguments. A local `const` initializer depending on a type parameter
can be evaluated when that type becomes known.
Recursion requires a completed result signature. Concrete applications share
instances keyed by the definition and ordered canonical type or failure-set
arguments.

Ownership analysis can combine borrowing relationships from different calls to the same generic function. It can therefore reject code that needs those relationships to remain separate, even when each call would be safe alone.

## Static parameters

A named function parameter may declare an explicit static input with
`const name: T`. Calls retain ordinary argument syntax and full source arity:

```carven run
fn add(value: i32, const offset: i32) -> i32 {
    const adjusted = offset + 1;
    return value + adjusted;
}

fn relay(value: i32, const offset: i32) -> i32 => add(value, offset);

fn example(value: i32) -> i32 {
    const offset = 2;
    return relay(value, offset);
}

println(example(10)); // 13
```

The parameter is an immutable value, without source-addressable storage. It
cannot combine `const` with Write (`&`) or Take (`&&`). Literal expressions,
explicit constants, enclosing static parameters and admitted operations on those
values can supply the input. Calls to `const fn` can compute it. A wrapper must
repeat the `const` parameter contract when forwarding a static input.

An ordinary runtime `let`, `var`, parameter, or `for` index does not qualify.
A direct call inside a `const` block or `const test` can pass a value computed there. The example prints `4` during static execution and `6` at runtime. The ordinary `if` reads `n` at execution. Using `const if` would require a static binding such as `const n = 2;`.

```carven run
const fn twice(const n: i32) -> i32 => n * 2;

const {
    let n = 2;
    if n == 2 { println(twice(n)); }
}

println(twice(3));
```

`const fn` and `const` parameters express separate properties: the former permits
execution of the function in static roots, while the latter fixes
an input at compilation. An ordinary function can have static parameters and
still execute its body at runtime. Declaring both does not move an ordinary call
or its runtime arguments to compilation.

Static argument expressions are evaluated and frozen in source order during
specialization. The residual call then evaluates the callee and runtime arguments
in source order. A `const fn` body uses these same specialization stages even
when called during static execution. Inside a `const` block or `const test`,
arguments instead execute together in source order, and the call selects an
instance using the resulting static values.

The compiler selects an instance by the source function and typed static values.
The generated C++ signature contains only runtime parameters. Two source calls
with equal static values can share that instance, while each static argument
expression retains its own static execution. Body-local `const` initializers
are static roots in their static environment.

Functions with static parameters require direct calls and cannot be imported from
or exported to C++. Lambda parameters and callable-view types do not accept
`const` parameters.

Async source functions use the same static-parameter instance selection. The
residual body keeps its async execution identity and only runtime parameters are
captured by the cold operation. `const async fn` additionally permits cooperative
static execution through await and lexical children. A synchronous
`const fn` can return a cold operation without executing it.

## Static control

Use `const if` or `const match` to choose a branch for an instance. A selected expression can determine its type. With no result annotation, the selected returns determine the function's result for that instance. An explicit result binds each instance, and can use a static parameter as in `fn zeros(const n: usize) -> [i32; n] { return {}; }`.

```carven run
fn select(const numeric: bool) {
    const if numeric { return 7; } else { return false; }
}

let squares: [i32; 3] = const for n in 1..4 => n * n;
let mixed = const for n in 0..2 =>
    const if n == 0 { true } else { 42 };
println(select(true), select(false), squares, mixed);
```

The array contains 1, 4 and 9. The other expansion produces the tuple `(true, 42)`. A value-form `const for` defaults to a tuple. A target array requires its exact element count. A target `Vector<T>` receives elements of type `T`. Each iteration can specialize its body independently. Use an ordinary loop to process a sequence whose length is known only during execution.

The statement form `const for item in items { ... }` expands a static sequence. A static selection can skip the remaining work in an iteration or end expansion with `continue` or `break`. A runtime decision cannot change the number of expansions. A selected iteration can provide static ordinals for [field access](reflection.md).

Use `const if T is U` to compare types or `const if value is U` to test the type of a value. A named callback parameter such as `const less: fn(T, T) -> bool` fixes the call target. The selected target must itself support static execution when reached in a static computation.

Unselected arms still undergo independent checks such as name lookup and validation of known concrete types. Dependent checks await a selected instance. See [constants](constants.md) for preparation order and side effects.
