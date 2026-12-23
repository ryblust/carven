#pragma once

#include <carven/runtime/simd/types.hpp>

#include <string_view>

namespace carven::runtime::detail {

template<typename Bytes>
auto utf8_blocks_are_valid(std::string_view text) noexcept -> bool;

// The SIMD type names the same backend in the declaration and provider.
extern template auto utf8_blocks_are_valid<simd::U8x32>(std::string_view text) noexcept -> bool;

} // namespace carven::runtime::detail
