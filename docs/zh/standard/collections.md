# 序列、集合与批处理

[标准库](README.md) · [std::collections](../../standard/api/collections.md) · [std::order](../../standard/api/order.md) · [std::parallel](../../standard/api/parallel.md) · [std::simd](../../standard/api/simd.md) · [English](../../standard/collections.md)

## 选择存储方式

存放固定数量的元素时用数组 `[T; N]`。只需要读取已有元素时用切片 `[T]`。要自己保存元素，数量又会变化时，用 `Vector<T>`。这三种类型都支持下列操作。

| 调用 | 合同 |
| --- | --- |
| `length()`、`is_empty()` | 以 `usize` 返回元素个数，或判断是否为空 |
| `first()`、`last()` | 序列须非空。可写的数组和向量允许直接修改所选元素 |
| `slice()`、`slice(start, end)` | 借用整个序列或半开区间 `[start, end)`，要求 `start <= end <= length()` |
| `contains(x)`、`index_of(x)` | 从前向后比较。返回布尔值或表示首次匹配位置的 `Lookup<usize>` |

```carven run
import std::order using sort;

var scores: Vector<i32> = [8, 3, 5];
scores.push(1);
sort(&scores);
println(scores.pop());
println(scores.first());
```

程序依次输出 8 和 1。`Vector<T>::new()` 创建空向量，`::with_capacity(n)` 为至少 `n` 个元素预留空间，`::from_slice(values)` 复制元素。

- `capacity()` 以元素计量容量。`reserve(n)` 按需扩容，长度保持不变。扩容可能使元素迁移。
- `push(x)` 复制具名元素，`push(&&x)` 转交元素，`append(values)` 复制切片中的元素。
- `pop()` 从非空向量取出末项。`remove(i)` 取出有效下标处的元素，并前移后续元素。`truncate(n)` 移除超过长度 `n` 的尾部元素，向量不会增长。`clear()` 移除全部元素。后两种操作保留容量。

## 建立键索引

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

程序把已存入的计数更新为 2。`insert` 接管输入，遇到重复键时返回假并保留原值。`find` 返回只读指针，`find_mut` 返回可写指针。键不存在时返回 `nullptr`。改变映射结构前先结束指针的使用。`remove` 返回 `.Found(value)` 或 `.Missing`。用 `entries()` 借用条目进行遍历。

`HashSet<T>` 保存互异的键。`values()` 借用元素，`into_values()` 消耗集合。对于固定且没有重复项的键列表，可用 `StaticIndex<K>::new(keys)`。索引借用列表，`find` 返回原始位置。

`valid_key<T>()` 接受整数、`bool`、`char`、`str`、`String`，以及由合法键组成的数组和元组。`digest` 计算键的散列，`same` 使用同类型相等比较。文本和字节可用 `hash_text` 和 `hash_bytes`。分块时用 `ByteDigest::new()` 创建状态，对每块调用 `update`，最后用 `value()` 取出两个 `u64` 值。记录可以选择标识自身的字段组成元组键。

## 排序与并行操作

`sorted_indices(keys)` 返回从输出位置到输入下标的稳定排列。`sort(&items)` 将排列应用到向量，保留原存储，另用临时空间保存下标。整数和文本有默认顺序。其他键用 `sorted_indices_by` 或 `sort_by` 并提供满足严格弱序的比较函数。比较浮点数时需确定 NaN 的顺序。

`map(items, work, slots)` 借用元素直到调用结束，按输入顺序交付结果和失败。槽位数须为正，并包含调用方。`map_prepared` 在调用方依次准备输入，再转交给工作函数。发生失败时，后续输入可能已准备好。返回 `(input, bytes)` 可统计预取量。使字节量越过阈值的那一项仍可进入。

## SIMD

从 `std::simd` 导入向量和掩码。第零个通道对应掩码最低位。

| Vector · 向量 | Mask · 掩码 | Bits · 位表示 |
| --- | --- | --- |
| `u8x16`, `u8x32` | `mask16`, `mask32` | `u16`, `u32` |
| `f32x4`, `f32x8` | `mask4`, `mask8` | `u8` |

```carven run
import std::simd using u8x16;

let data = u8x16::splat(7);
println((data == 7).count());
```

- `splat` 广播一个值。`from_array` 和 `to_array` 复制所有通道。`load(values, offset)` 需要完整窗口，`load_partial(values, offset, fill)` 填充缺少的通道。偏移以元素为单位，部分加载允许从末尾开始。
- `lane(i)` 读取通道，`with_lane(i, x)` 返回更新的副本。`swizzle(indices)`、`extract(right, offset)` 和逐字节移动 0 到 7 位的 `shift_left`、`shift_right` 需要静态控制值。字节向量的 `lookup(indices)` 为每个下标返回一个字节，超出表范围的位置返回零。`sum()` 返回类型为 `usize` 的精确和。
- 字节加减法按通道回绕。浮点通道支持算术和[浮点方法](values.md)。比较产生掩码。用 `from_bits` 或 `prefix` 创建掩码，用 `bits`、`any`、`all`、`count` 或 `first_or(fallback)` 查看结果。`select(yes, no)` 按通道选择。

[std::simd.bytes](../../standard/api/simd.bytes.md) 和 [std::simd.floats](../../standard/api/simd.floats.md) 提供带有效通道掩码的块，统计匹配数前先应用尾块掩码。[std::simd.scan](../../standard/api/simd.scan.md) 可组合静态字节集，用于计数、查找和扫描前缀。`find_byte`、`find_where` 和 `find_from` 未找到时返回输入长度。`prefix_end` 返回第一个不在集合中的位置或输入长度。
