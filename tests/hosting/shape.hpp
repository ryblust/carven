#pragma once

#include "../../tools/hosting/src/shape.hpp"

#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

namespace hosting_shape_test {

struct Record {
    int first;
    int second;
};

// Source descriptor order is independent of each field's physical member.
constexpr auto carven_fields(Record*) noexcept {
    return std::tuple {
        std::pair {std::string_view("second"), &Record::second},
        std::pair {std::string_view("first"), &Record::first}
    };
}

struct Choice {
    int value;
};

constexpr auto first(int value) noexcept -> Choice {
    return {value};
}

constexpr auto second(int value) noexcept -> Choice {
    return {value + 100};
}

constexpr auto carven_cases(Choice*) noexcept {
    return std::tuple {
        std::pair {std::string_view("Second"), &second},
        std::pair {std::string_view("First"), &first}
    };
}

using carven::hosting::detail::enum_case;
using carven::hosting::detail::field;

static_assert(field<"first">(Record {42, 13}) == 42);
static_assert(field<"second">(Record {42, 13}) == 13);
static_assert(std::is_same_v<decltype(field<"first">(std::declval<Record&>())), int&>);
static_assert(std::is_same_v<decltype(field<"first">(std::declval<const Record&>())), const int&>);
static_assert(std::is_same_v<decltype(field<"first">(std::declval<Record&&>())), int&&>);
static_assert(enum_case<"First", Choice>().second(7).value == 7);
static_assert(enum_case<"Second", Choice>().second(7).value == 107);

} // namespace hosting_shape_test
