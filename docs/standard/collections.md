# Sequences, collections, and bulk work

[Standard library](README.md) · [std::collections](api/collections.md) · [std::order](api/order.md) · [std::parallel](api/parallel.md) · [std::simd](api/simd.md) · [中文](../zh/standard/collections.md)

## Choose storage

Choose a container by how you use the elements. An array `[T; N]` has a fixed length. A slice `[T]` borrows elements for reading. A `Vector<T>` owns its elements and can grow. All three support the operations below.

| Call | Contract |
| --- | --- |
| `length()`, `is_empty()` | Element count as `usize`, or an emptiness test |
| `first()`, `last()` | Require a nonempty sequence. On writable arrays and vectors the selected element can be updated directly |
| `slice()`, `slice(start, end)` | Borrow the entire sequence or the half-open range `[start, end)`. Require `start <= end <= length()` |
| `contains(x)`, `index_of(x)` | Compare from the front. Return a Boolean or `Lookup<usize>` with the first matching index |

```carven run
import std::order using sort;

var scores: Vector<i32> = [8, 3, 5];
scores.push(1);
sort(&scores);
println(scores.pop());
println(scores.first());
```

The program prints 8, then 1. `Vector<T>::new()` starts empty. `::with_capacity(n)` reserves space for at least `n` elements. `::from_slice(values)` copies elements.

- `capacity()` reports available storage in elements. `reserve(n)` increases capacity as needed without changing length. Growth can relocate elements.
- `push(x)` copies a named element. `push(&&x)` transfers it. `append(values)` copies a slice.
- `pop()` returns the last element of a nonempty vector. `remove(i)` returns the element at a valid index and shifts the tail. `truncate(n)` drops elements beyond length `n` and never grows the vector. `clear()` removes all elements. Both retain capacity.

## Index keys

```carven run
import std::collections using HashMap;

var counts = HashMap<String, usize>::new();
counts.insert("red", 1);
let count = counts.find_mut("red");
if count != nullptr {
    *count += 1;
    println(*count);
}
```

The program updates the stored count to 2. `insert` takes ownership of its inputs and returns false for a duplicate, preserving the first value. `find` returns a read pointer, `find_mut` a writable pointer. A missing key gives `nullptr`. Finish using the pointer before changing the map structure. `remove` returns `.Found(value)` or `.Missing`. Use `entries()` for a borrowed traversal.

`HashSet<T>` stores unique keys. `values()` borrows them, while `into_values()` consumes the set. For a fixed list of unique keys use `StaticIndex<K>::new(keys)`. It borrows the list and returns original positions from `find`.

`valid_key<T>()` accepts integers, `bool`, `char`, `str`, `String`, and arrays and tuples made from valid keys. `digest` hashes keys. `same` uses same-type equality. For text and bytes use `hash_text` and `hash_bytes`. To process chunks, call `ByteDigest::new()`, `update` for each chunk and `value()` to retrieve a pair of `u64` values. For a record, select the fields that identify it and use a tuple key.

## Order and parallel work

`sorted_indices(keys)` returns a stable permutation from output position to input index. `sort(&items)` applies that permutation to a vector, preserving its allocation and using temporary index storage. Integers and text have a default ordering. For other keys use `sorted_indices_by` or `sort_by` with a strict weak order. Define how a floating comparison handles NaN.

`map(items, work, slots)` borrows elements until completion and observes results and failures in input order. Use a positive slot count including the caller. `map_prepared` runs preparation in order on the caller and transfers each input to a worker. Preparation may run ahead of failure. Return `(input, bytes)` to account for prefetching. The byte threshold permits the item that crosses it.

## SIMD

Import vectors and masks from `std::simd`. Lane zero maps to the lowest mask bit.

| Vector · 向量 | Mask · 掩码 | Bits · 位表示 |
| --- | --- | --- |
| `u8x16`, `u8x32` | `mask16`, `mask32` | `u16`, `u32` |
| `f32x4`, `f32x8` | `mask4`, `mask8` | `u8` |

```carven run
import std::simd using u8x16;

let data = u8x16::splat(7);
println((data == 7).count());
```

- `splat` broadcasts one value. `from_array` and `to_array` copy all lanes. `load(values, offset)` needs a complete window. `load_partial(values, offset, fill)` fills missing lanes. Offsets count elements and may reach the end for a partial load.
- Read with `lane(i)` or update a copy with `with_lane(i, x)`. Use static controls for `swizzle(indices)`, `extract(right, offset)` and per-byte `shift_left` or `shift_right` by 0 to 7 bits. Byte-vector `lookup(indices)` returns one byte per index and zero for an index outside the table. `sum()` returns the exact sum as `usize`.
- Byte addition and subtraction wrap in each lane. Floating lanes support arithmetic and the [floating methods](values.md). Comparisons produce masks. Create masks with `from_bits` or `prefix`. Inspect with `bits`, `any`, `all`, `count` or `first_or(fallback)`. `select(yes, no)` chooses per lane.

[std::simd.bytes](api/simd.bytes.md) and [std::simd.floats](api/simd.floats.md) provide blocks with an active mask for the tail. Apply it before counting matches. [std::simd.scan](api/simd.scan.md) combines static byte sets for counting, searching, and scanning a prefix. `find_byte`, `find_where` and `find_from` return the input length on a miss. `prefix_end` returns the first position outside the set or the input length.
