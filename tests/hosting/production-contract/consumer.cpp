#include "carven/api/component.hpp"
#include "carven/api/consumer.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <tuple>
#include <type_traits>
#include <utility>

namespace component = carven::api::component;
namespace consumer = carven::api::consumer;

using component::Report;
static_assert(std::is_same_v<Report, decltype(component::original())>);
static_assert(std::is_same_v<Report, decltype(consumer::narrowed(0))>);
constexpr auto fields = carven_fields(static_cast<Report*>(nullptr));
static_assert(carven_type_name(static_cast<Report*>(nullptr)) == "component.Report");
static_assert(std::tuple_size_v<decltype(fields)> == 6);
static_assert(std::get<0>(fields).first == "code" && std::get<1>(fields).first == "first");
static_assert(std::get<2>(fields).first == "last" && std::get<3>(fields).first == "shares_backing");
static_assert(std::get<4>(fields).first == "independent_backing" && std::get<5>(fields).first == "boolean_payload");

template<std::size_t Index>
constexpr decltype(auto) field(const Report& value) {
    return value.*std::get<Index>(fields).second;
}

static_assert(std::is_same_v<decltype(field<0>(std::declval<const Report&>())), const std::int32_t&>);
static_assert(std::is_same_v<decltype(field<5>(std::declval<const Report&>())), const bool&>);

auto main() -> int {
    const auto original = component::original();
    const auto narrowed = consumer::narrowed(42);
    if (field<0>(original) != 17 || field<1>(original) != 17 || field<2>(original) != 42
        || field<0>(narrowed) != 23 || field<1>(narrowed) != 23 || field<2>(narrowed) != 42
        || !field<3>(original) || !field<3>(narrowed) || !field<4>(original) || !field<4>(narrowed)
        || !field<5>(original) || field<5>(narrowed) || field<2>(consumer::narrowed(17)) != 17) {
        return 1;
    }
    std::puts("generic implementations, reflected ABI, and frozen backing verified");
}
