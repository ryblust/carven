# Data representation and layout

**Status** · Exploration

## Summary

Compare smaller representations against the cost of constructing, accessing
and sharing them. A field permutation, an enum encoding and a compact reader
solve different problems. Select each against a concrete workload and state
which addresses, native interfaces and lifetime guarantees it preserves.

## Context

Current target planning places declarations and resolves completeness across
generated units. Payload enums already use tagged unions or `std::variant`.
Tuples use recursive storage with direct element construction. Further changes
need evidence from the actual carrier, including the size and stride of its
enclosing objects.

## Design

### Representation and access

Keep field identity, logical alternatives and source order in the checked
program. For each selected native type, record its target assumptions,
physical mapping, operations and fallback. Use the same plan in definitions,
shared headers, calls, retained data and static reconstruction. A local choice
of where to allocate an object cannot change its shared type layout.

Distinguish a field with an aligned live object from an encoded projection.
A decoded temporary cannot stand in for an addressable field. For example,
two Write arguments may alias and a callback may observe a write before the
call returns. Copying decoded values back on return changes those observations.
Keep ordinary storage when the interface requires an unsupported address.

### Record and tuple candidates

On a target with eight-byte alignment for `u64`, fields `u8, u64, u8` can
occupy 24 bytes. Keeping the first field in place and moving the other byte
ahead of the integer can reduce the stride to 16. Try stable decreasing
alignment after the first field, recording both directions of the permutation.
Compare with the original order and retain it when the gain is uncertain.

Begin with known scalar layouts and unobservable member lifecycles. Check
nested records and arrays recursively. Preserve source evaluation, reflection,
display and field access order, including defaults and named initializers.
C++ member order controls construction and reverse destruction. Account for
partial failure, implicit copying, assignment and any change to Read snapshots
from altered native traits. Retain direct construction for immovable members.

For large tuples, compare recursive storage with flat aggregates shared by
canonical tuple identity. Preserve nested shapes, unit positions, stable
element addresses, retained borrows and left-to-right short-circuit equality.
Measure definition size, template instantiation and native compilation.

### Compact carriers

For one payload and empty alternatives, list the states unavailable to a
valid payload and which states inner encodings already use. Padding can change
during ordinary copies. A Boolean plus an empty case could use a checked
integer encoding without ever creating an invalid C++ `bool`. A nullable
pointer needs distinct states for `None` and `Some(nullptr)`. A local proof
of non-nullness cannot reserve a state for every instance of the type.

For a pointer plus a small tag, start with controlled low bits. Establish the
address space, allocation and alignment guarantees, null encoding, supported
round trip and instrumentation modes. Include subobjects and imported
pointers. Restore the original pointer before access, release and native
calls. Unsupported targets keep separate fields. Tag bits convey no ownership
or liveness.

Cover construction, discrimination, projection, replacement, copy, Take and
destruction for each encoding. Verify C++20 constant reconstruction before
using it for retained data. A later application to outcomes must distinguish
success, every nominal failure, invocation stop and async cancellation.
Preserve the declared failure order at native boundaries.

### Relative links and frozen collections

Compare a fixed-size node pool with an immutable collection of variable-size
records.

- **Pool.** Choose an index or byte offset, width and null value. Retain pool
  identity across copies and calls. Check arithmetic, alignment, type and
  element boundaries before resolution. Reject overflow before publication.
  Relocation may preserve handles while invalidating views. Specify the set
  of nodes and outbound links that can move together. Copying a single node
  may require rebasing. Start without slot reuse. Reuse would require a stale
  handle policy, generation wraparound rules and separate reclamation and
  concurrency guarantees.
- **Collection.** Build and verify records before publishing a borrowed reader.
  Compare a sequential scan with an offset table for random access. Decode
  unaligned bytes as values. A typed borrow requires a live aligned object.
  On failure destroy completed contents, invalidate construction handles and
  release storage. Measure conversion to ordinary values and final cleanup.

Start with acyclic scalar and text contents. Use one reader contract for
runtime and static construction. Retain the reachable logical values before
assigning offsets. Sharing and cycles require preserved identity, a closed
graph, valid access and legal relocation. Exclude external pointers and
native resources until their lifetimes can be represented.

## Open decisions

### OPEN-01 — Target contract and native forms

Compare a small target table verified by generated assertions with layout
queries to the selected native toolchain. Identify the ABI, relevant compiler
options, scalar sizes and alignments, pointer model and encoding capabilities.
Cross builds must avoid host layout guesses and executing target probes.
Reject incompatible inputs across units sharing an ABI.

Independently evaluate provisional `struct(c)` and `struct(cpp)` forms.
The former needs recursively compatible fields and matching C declarations.
The latter would preserve source member order and native member lifetimes.
Specify supported nested types, padding and native consumers. Matching an
existing foreign type or a different compiler ABI needs explicit evidence.

### OPEN-02 — Record ordering and observability

Given OPEN-01, determine which record families permit reordering. Verify
parent and first-field address equality, nested erased-pointer comparisons
and pointer recovery across static, interpreted and native execution. Require
a traversal benefit after sequencing and cleanup costs.

### OPEN-03 — First compact carrier

Choose a scalar enum or a pointer-plus-state handle using a complete state
table, target evidence, address policy and measured decoding cost. Include
the cost of extra alignment and a tested ordinary fallback.

### OPEN-04 — Collection interface

Choose a workload that justifies a pool or frozen reader. Specify ownership,
copying, invalidation, overflow and failure behavior. Establish which accesses
need addresses and which can return decoded values.

## Deferred work

- **DEFER-01 — Access-driven layout.** Reopen when locality or splitting hot
  and cold fields beats simple alignment ordering in a repeatable workload.
  Compare arrays of structures, structures of arrays and blocked forms.
  Account for profile invalidation, bounded search, conversion and coupled
  writes to packed memory locations.
- **DEFER-02 — High-bit tags and multiple payloads.** Reopen for a measured
  carrier and target with explicit support for pointer authentication,
  tagging, instrumentation and any capability state. Verify nested encodings
  and boundary costs.
- **DEFER-03 — Packed records and binary images.** Reopen for a mapped or
  interchange format with specified widths, endianness, alignment, versioning
  and input validation. Define mutation and object lifetime. Bytewise equality
  must respect field semantics, including floating-point values and padding.

## Validation

Compare the ordinary layout and several legal permutations, using one plan
throughout each ABI domain. Report field mappings, padding, encoding choices
and fallback reasons. Compile separate C++20 consumers and check native layout
only with queries valid for the type. Include C consumers for any C form.

Check reordered effectful initializers, early failure, address escape, every
tag and null case, malformed input, wrong pools, growth, stale views and
cross-module retained backing. Confirm cleanup counts and logical results
across supported execution modes.

Measure payload and stride, index and generation metadata, pool slack,
construction scratch space, allocations, peak resident memory, compilation,
traversal, random lookup and teardown. Include regressions for small inputs
and enclosing types.

## References

### Compiler and runtime precedents

- [Rust type layout](https://doc.rust-lang.org/reference/type-layout.html), [Option representation](https://doc.rust-lang.org/std/option/#representation), and [rustc layout implementation](https://github.com/rust-lang/rust/blob/master/compiler/rustc_abi/src/layout.rs)
- [Rust layout randomization](https://doc.rust-lang.org/unstable-book/compiler-flags/randomize-layout.html)
- [Swift type layout](https://github.com/swiftlang/swift/blob/main/docs/ABI/TypeLayout.rst) and [library evolution](https://www.swift.org/blog/library-evolution/)
- [LLVM PointerIntPair](https://llvm.org/doxygen/PointerIntPair_8h_source.html)
- [LLVM non-integral pointers](https://llvm.org/docs/LangRef.html#non-integral-pointer-type) and [Clang HWASan](https://clang.llvm.org/docs/HardwareAssistedAddressSanitizerDesign.html)
- [V8 pointer compression](https://v8.dev/blog/pointer-compression)
- [Goose specification](https://github.com/aardappel/goose/blob/master/docs/goose_spec.md) and [benchmark summary](https://github.com/aardappel/goose/blob/master/bench/summary.md)
- [C++ member initialization](https://eel.is/c++draft/class.base.init) and [pointer reinterpretation](https://eel.is/c++draft/expr.reinterpret.cast)

### Research

- Baudon, Radanne, and Gonnord, [Bit-Stealing Made Legal](https://perso.ens-lyon.fr/thais.baudon/icfp2023.pdf), ICFP 2023
- Elsman, [Double-Ended Bit-Stealing for Algebraic Data Types](https://doi.org/10.1145/3674628), ICFP 2024
- Singhal et al., [Optimizing Layout of Recursive Datatypes with Marmoset](https://arxiv.org/html/2405.17590v1), ECOOP 2024
- Jamet and Vollmer, [Type-Safe and Portable Support for Packed Data](https://drops.dagstuhl.de/entities/document/10.4230/LIPIcs.ECOOP.2025.38), ECOOP 2025
- Cronburg and Guyer, [Floorplan: Spatial Layout in Memory Management Systems](https://arxiv.org/abs/1909.05339), GPCE 2019
