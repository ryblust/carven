#pragma once

#include "value.hpp"

namespace carven::evaluation::native {

auto host_binding(std::string_view name) noexcept -> bool;

template<typename Command>
auto build_catalog(const Command& command, bool query) noexcept -> Catalog;

} // namespace carven::evaluation::native
