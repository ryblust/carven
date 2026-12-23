#pragma once

#include <carven/runtime/value/void.hpp>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace carven::runtime {

template<typename... Elements>
struct Tuple;

template<>
struct Tuple<> final {};

namespace detail {

// The terminator is distinct from any source-level empty tuple stored in the element.
template<typename Element>
struct TupleEnd final {
    constexpr TupleEnd() noexcept = default;

    constexpr TupleEnd(Tuple<>) noexcept {}
};

} // namespace detail

// Nested aggregate initialization constructs each element directly in its final
// storage, including elements with neither copy nor move constructors.
template<typename Head, typename... Tail>
struct Tuple<Head, Tail...> final {
    [[no_unique_address]] Head head;
    [[no_unique_address]] std::
        conditional_t<sizeof...(Tail) == 0, detail::TupleEnd<Head>, Tuple<Tail...>> tail;
};

// Equality is selected when used, after recursive element types can be complete.
template<typename... Elements>
    requires ((requires (const Elements& left, const Elements& right) {
                  static_cast<bool>(left == right);
              }) && ...)
constexpr auto operator==(const Tuple<Elements...>& left, const Tuple<Elements...>& right) noexcept
    -> bool {
    if constexpr (sizeof...(Elements) == 0) {
        return true;
    } else if constexpr (sizeof...(Elements) == 1) {
        return static_cast<bool>(left.head == right.head);
    } else {
        return static_cast<bool>(left.head == right.head) && left.tail == right.tail;
    }
}

template<std::size_t Index, typename Head, typename... Tail>
constexpr auto tuple_get(Tuple<Head, Tail...>& value) noexcept -> decltype(auto) {
    static_assert(Index < 1 + sizeof...(Tail));
    if constexpr (Index == 0) {
        return (value.head);
    } else {
        return tuple_get<Index - 1>(value.tail);
    }
}

template<std::size_t Index, typename Head, typename... Tail>
constexpr auto tuple_get(const Tuple<Head, Tail...>& value) noexcept -> decltype(auto) {
    static_assert(Index < 1 + sizeof...(Tail));
    if constexpr (Index == 0) {
        return (value.head);
    } else {
        return tuple_get<Index - 1>(value.tail);
    }
}

template<std::size_t Index, typename Head, typename... Tail>
constexpr auto tuple_get(Tuple<Head, Tail...>&& value) noexcept -> decltype(auto) {
    return std::move(tuple_get<Index>(value));
}

template<std::size_t Index, typename Head, typename... Tail>
constexpr auto tuple_get(const Tuple<Head, Tail...>&& value) noexcept -> decltype(auto) {
    return std::move(tuple_get<Index>(value));
}

} // namespace carven::runtime
