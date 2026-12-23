#pragma once

#include <carven/providers/tests/fixtures/providers/concrete.hpp>

#include <type_traits>

namespace provider_fixture {

namespace contract = carven::providers::tests::fixtures::providers::concrete;

static_assert(
    carven_type_name(static_cast<contract::Entry*>(nullptr))
    == "tests.fixtures.providers.concrete.Entry"
);
static_assert(
    contract::consume::service.parameter_accesses[0]
    == carven::runtime::hosting::ParameterAccess::Take
);
static_assert(contract::read::source_name == "read");
static_assert(std::is_same_v<contract::make::Result, contract::Entry>);
static_assert(std::is_same_v<contract::make::Parameter<1>, contract::Missing>);
static_assert(std::is_same_v<contract::make::Parameter<2>, contract::Rejected>);

inline auto make(
    contract::make::Argument<0> mode,
    contract::make::Argument<1> missing,
    contract::make::Argument<2> rejected
) noexcept -> contract::make::Completion {
    if (mode == 1) {
        return contract::make::Completion::failure(missing);
    }
    if (mode == 2) {
        return contract::make::Completion::failure(rejected);
    }
    return contract::make::Completion::success(contract::Entry {35});
}

inline auto read(contract::read::Parameter<0> entries) noexcept -> contract::read::Result {
    static constexpr auto field =
        std::get<0>(carven_fields(static_cast<contract::Entry*>(nullptr)));
    static_assert(field.first == "value");
    return entries[0].*field.second + entries[1].*field.second;
}

inline auto consume_native(contract::consume::Argument<0> value) noexcept
    -> contract::consume::Result {
    return value;
}

} // namespace provider_fixture

// An unqualified lookup or an unguarded function-like macro must not change the binding.
namespace carven::provider_fixture {

inline auto consume_native(int) noexcept -> int {
    return -1;
}

}

#define consume_native(...) (-2)
