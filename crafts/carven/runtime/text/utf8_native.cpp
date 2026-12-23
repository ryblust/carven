#include <carven/runtime/text/utf8_blocks.hpp>
#include <carven/runtime/text/utf8_native.hpp>

#include <string_view>

namespace carven::runtime::detail {

template auto utf8_blocks_are_valid<simd::U8x32>(std::string_view text) noexcept -> bool;

} // namespace carven::runtime::detail
