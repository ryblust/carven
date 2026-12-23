# Static reflection

[Documentation](../README.md) · [Contents](README.md) · [中文](../zh/language/reflection.md)

Use static reflection to work with the fields or cases of a type without listing each one by hand. Import the operations you need from `std::meta`. Use `meta<T>()` to inspect a declaration, `field` to read or update a field, and `construct` to build a value.

## Read or update a field

```carven run
import std::meta using { construct, field, meta }

struct Span { start: i32, end: i32 }

fn advance(&position: i32) {
    position += 1;
}

var span = construct<Span>((2, 8));
advance(&field(span, 0));
const for member in meta<Span>().fields {
    println(member.name, field(span, member));
}
```

The loop prints `start 3` and `end 8`. The call `field(span, 0)` selects the same storage as `span.start`. The `&` lets `advance` change it. The projection keeps the access and lifetime of the source. A user function that returns a field by value follows ordinary value semantics.

A static ordinal selects by position. A field descriptor also identifies the declaration. A helper can select and return a descriptor during static evaluation, leaving the projection at the call site. Recreating display strings or using a descriptor from a different owner cannot establish this identity.

## Query types

`meta<T>()` returns `TypeInfo<T>` with a display name, a `TypeKind` category, a slice of `FieldInfo<T>` in `fields` and a slice of `CaseInfo` in `cases`. Both list declarations in order. Use `kind` for categories such as `.Tuple` or `.SignedInteger` and `const if T is U` for exact type identity.

Field metadata includes `name`, `index` and `type_name`. In a type position, `meta<T>(i)` selects the field or tuple element type. Index zero selects the array element type even for an empty array. `meta<E>(i, j)` selects payload type `j` of case `i`. Indices must be static and valid. If a construction already determines a generic factory's result, let the destination infer the type.

```carven run
import std::meta using { is_integer, meta, supports }

struct Pair { number: i32, ready: bool }

const {
    assert(is_integer<meta<Pair>(0)>());
    assert(supports<meta<Pair>(1)>(.Equality));
    assert(!supports<Pair>(.Equality));
}
println(meta<Pair>().fields[0].type_name);
```

`supports<T>` queries same-type equality, copying or default initialization through `.Equality`, `.Copy` or `.Default`. Access to an actual variable, equality across different types and collection key requirements are separate checks. Ordinary predicates such as `is_integer<T>()` group related types.

## Construct an enum and inspect its active case

```carven run
import std::meta using { active_case, construct }

enum Event { Stop, Count(i32), Changed((i32, i32)) }

let count = construct<Event>(1, (7,));
println(active_case(count).name);
let change = construct<Event>(2, ((1, 3),));
println(active_case(change).payload_count);
```

This prints `Count` and `1`. The `index` is zero-based declaration order even for explicit integer cases. Supply `()` for no payload, `(7,)` for one integer, and `((1, 3),)` for one tuple. A struct likewise takes one tuple element per field in declaration order.

`active_case(value)` reads the active case once, preserving the payload. It returns `CaseInfo` with `name`, `index` and `payload_count`. Use `match` to extract the data. Map stable external tags to cases before construction. Reordering declarations can change indices.
