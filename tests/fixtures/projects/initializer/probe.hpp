#pragma once

#include <string_view>

namespace initializer_probe {

auto observe(std::string_view text) noexcept -> int;
auto released(int scalar) noexcept -> bool;

} // namespace initializer_probe
