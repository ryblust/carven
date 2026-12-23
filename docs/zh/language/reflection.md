# 静态反射

[文档](../README.md) · [本节目录](README.md) · [English](../../language/reflection.md)

静态反射可以让同一段代码处理不同类型的字段或枚举成员，省去逐个列举的工作。从 `std::meta` 导入需要的操作。用 `meta<T>()` 查看声明，用 `field` 读取或修改字段，用 `construct` 构造新值。

## 读取和修改字段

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

循环依次打印 `start 3` 和 `end 8`。`field(span, 0)` 与 `span.start` 指向同一个位置，`&` 使 `advance` 可以修改它。投影保留来源的访问权限和生命周期。用户函数按值返回字段时，结果遵守普通值语义。

静态序号按位置选择字段，字段描述符还标明声明身份。辅助函数可以在静态执行时选择并返回描述符，调用者再对实际对象做投影。重新拼出相同的文本，或取另一个类型中序号相同的描述符，都不能证明这个身份。

## 查询类型

`meta<T>()` 返回 `TypeInfo<T>`，包含显示名、`TypeKind` 类别、由 `FieldInfo<T>` 组成的 `fields` 切片，以及由 `CaseInfo` 组成的 `cases` 切片。两个切片都按声明排序。用 `kind` 判断 `.Tuple` 或 `.SignedInteger` 等类别，用 `const if T is U` 判断完整类型是否相同。

字段信息包括 `name`、`index` 和 `type_name`。在类型位置用 `meta<T>(i)` 取得字段或元组元素的类型。数组用序号零取得元素类型，即使长度为零也适用。`meta<E>(i, j)` 取得第 `i` 个枚举分支的第 `j` 个载荷类型。序号必须静态已知且有效。如果构造目标已确定泛型工厂的结果，可以由目标推导类型。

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

用 `supports<T>` 搭配 `.Equality`、`.Copy`、`.Default` 分别查询同型相等比较、复制和默认初始化。变量能否访问、异型能否比较、能否作为集合键，需要分别判断。普通谓词如 `is_integer<T>()` 可以将相关类型归为一类。

## 构造枚举并查看当前分支

```carven run
import std::meta using { active_case, construct }

enum Event { Stop, Count(i32), Changed((i32, i32)) }

let count = construct<Event>(1, (7,));
println(active_case(count).name);
let change = construct<Event>(2, ((1, 3),));
println(active_case(change).payload_count);
```

输出为 `Count` 和 `1`。`index` 从零开始，即使有显式整数值也按声明顺序编号。无载荷传 `()`，一个整数传 `(7,)`，一个元组传 `((1, 3),)`。构造结构体时，元组各项也按声明顺序对应各字段。

`active_case(value)` 读取一次当前分支，保留载荷，返回包含 `name`、`index` 和 `payload_count` 的 `CaseInfo`。提取数据用 `match`。读取外部数据时，先将稳定的外部标签映射到已知分支，再进行构造。调整声明顺序可能改变序号。
