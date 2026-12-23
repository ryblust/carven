#pragma once

#include <cstdint>
#include <string_view>

namespace products {

auto validate(std::string_view text) -> std::uint64_t;
auto record_fields(std::string_view text) -> std::uint64_t;
auto record_text_bytes(std::string_view text) -> std::uint64_t;

} // namespace products
