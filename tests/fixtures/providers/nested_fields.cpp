#include <carven/providers/tests/fixtures/providers/nested_fields.hpp>
#include <carven/runtime/collection/vector.hpp>
#include <carven/runtime/value/tuple.hpp>

#include <string>
#include <utility>
#include <variant>

namespace carven::providers::tests::fixtures::providers::nested_fields {

auto from_slice::invoke(Argument<0> items) noexcept -> Completion {
    const SliceItem& first = items[0];
    return Completion::success(first.code);
}

auto from_tuple::invoke(Argument<0> items) noexcept -> Completion {
    const TupleItem& first = carven::runtime::tuple_get<0>(items);
    return Completion::success(first.code + carven::runtime::tuple_get<1>(items));
}

namespace {

using carven::runtime::Tuple;
using carven::runtime::Vector;
using carven::runtime::tuple_get;

struct Value;
using Member = Tuple<std::string, Value>;

struct Node final {
    std::variant<Tuple<>, Tuple<Vector<Member>>> data;
};

struct Value final {
    Node node;
};

struct Opaque final {};

template<typename T>
concept Equality = requires (const T& left, const T& right) { left == right; };

static_assert(!Equality<Tuple<Opaque>>);

struct Compared final {
    int value;
    int* calls;

    friend auto operator==(const Compared& left, const Compared& right) noexcept -> bool {
        ++*left.calls;
        return left.value == right.value;
    }
};

} // namespace

auto recursive_tuples::invoke() noexcept -> Completion {
    Value leaf {Node {Tuple<> {}}};
    Vector<Member> members;
    members.push(Member {std::string("child"), {std::move(leaf), {}}});
    Value original {Node {Tuple<Vector<Member>> {std::move(members), {}}}};
    auto copied = original;
    auto moved = std::move(copied);
    tuple_get<0>(*tuple_get<0>(std::get<1>(original.node.data)).begin()) = "changed";
    const auto& child = *tuple_get<0>(std::get<1>(moved.node.data)).begin();

    int calls = 0;
    const Tuple<Compared, Compared> left {{1, &calls}, {{2, &calls}, {}}};
    const Tuple<Compared, Compared> right {{9, &calls}, {{2, &calls}, {}}};
    const bool copied_child = tuple_get<0>(child) == "child"
        && std::holds_alternative<Tuple<>>(tuple_get<1>(child).node.data);
    return Completion::success(copied_child && !(left == right) && calls == 1);
}

auto from_array::invoke(Argument<0> items) noexcept -> Completion {
    const ArrayItem& first = items[0];
    return Completion::success(first.code);
}

auto from_callback::invoke(Argument<0> get) noexcept -> Completion {
    const auto result = get();
    const CallbackItem& item = result.success_if()->value;
    return Completion::success(item.code);
}

auto from_pointer::invoke(Argument<0> item) noexcept -> Completion {
    const PointerItem& value = *item;
    return Completion::success(value.code);
}

} // namespace carven::providers::tests::fixtures::providers::nested_fields
