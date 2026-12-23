#pragma once

#include "../../../src/evaluation/native/binding.hpp"

#include <bit>
#include <cstdint>
#include <utility>

namespace carven::testing::fixtures::real {

inline auto from_bits(std::uint64_t bits) noexcept -> double {
    return std::bit_cast<double>(bits);
}

inline auto catalog() noexcept -> carven::evaluation::native::Catalog {
    auto builder = carven::evaluation::native::CatalogBuilder();
    carven::evaluation::native::standard_bindings(builder);
    builder.operation<&from_bits>("carven::testing::fixtures::real::from_bits", false, true);
    return std::move(builder).finish();
}

} // namespace carven::testing::fixtures::real
