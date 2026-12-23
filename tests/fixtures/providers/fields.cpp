#include <carven/api/tests/fixtures/providers/fields.hpp>
#include <carven/providers/tests/fixtures/providers/fields.hpp>

#include <cassert>
#include <cstdint>
#include <tuple>
#include <type_traits>

namespace compiled = carven::api::tests::fixtures::providers::fields;
namespace providers = carven::providers::tests::fixtures::providers::fields;

using Surface = compiled::Surface;
using Empty = compiled::carven_fields_owner;
using Reflected = providers::read_reflected::Parameter<0>;

static_assert(std::is_same_v<Surface, providers::Surface>);
constexpr auto properties = carven_fields(static_cast<Surface*>(nullptr));
static_assert(std::is_aggregate_v<Surface> && std::is_standard_layout_v<Surface>);
static_assert(std::tuple_size_v<decltype(carven_fields(static_cast<Empty*>(nullptr)))> == 0);
constexpr auto generic = carven_fields(static_cast<Reflected*>(nullptr));
static_assert(std::get<0>(generic).first == "value");
static_assert(std::is_same_v<decltype(std::get<0>(generic).second), std::int32_t Reflected::*>);

namespace carven::providers::tests::fixtures::providers::fields {

auto check::invoke(Argument<0> value, Argument<1> owner) noexcept -> Completion {
    assert(owner.salutation == value);
    return Completion::failure(Denied {.code = value + 10});
}

auto read_reflected::invoke(Argument<0> value) noexcept -> Completion {
    return Completion::success(value.*std::get<0>(generic).second);
}

} // namespace carven::providers::tests::fixtures::providers::fields

int main() {
    auto record = compiled::make(11);
    assert(record.salutation == 11);
    assert(std::get<0>(properties).first == "Surface");
    assert(record.*std::get<0>(properties).second == 2);
    assert(std::get<1>(properties).first == "template");
    assert(record.*std::get<1>(properties).second == 3);
    assert(std::get<2>(properties).first == "carven_fields");
    assert(record.*std::get<2>(properties).second == 5);
    assert(std::get<3>(properties).first == "carven_fields_inventory");
    assert(record.*std::get<3>(properties).second == 7);
    const auto reflected = compiled::generic_fields(19);
    assert(reflected.success_if() != nullptr && reflected.success_if()->value == 19);
    assert(compiled::recover(record).success_if()->value == 22);
    assert(record.salutation == 12);
}
