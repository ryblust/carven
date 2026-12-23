#pragma once

#include <carven/runtime/simd/types.hpp>
#include <carven/runtime/text/scalar.hpp>
#include <carven/runtime/text/validation.hpp>

#include <string_view>
#include <type_traits>

// Managed builds link the provider. Direct C++ use can instantiate the same
// SIMD definition in the consumer, including standalone compiler output.
#if defined(CARVEN_LINKED_RUNTIME)
#include <carven/runtime/text/utf8_native.hpp>
#else
#include <carven/runtime/text/utf8_blocks.hpp>
#endif

namespace carven::runtime {

constexpr auto utf8_is_valid(std::string_view text) noexcept -> bool {
    if (!std::is_constant_evaluated() && simd::uses_native_backend && text.size() >= 32) {
        return detail::utf8_blocks_are_valid<simd::U8x32>(text);
    }
    return detail::utf8_scalar_is_valid(text);
}

// Validates ingress without replacing borrowed storage or extending its lifetime.
// Invalid input terminates.
constexpr auto checked_utf8(std::string_view text, SourceSite site) noexcept -> std::string_view {
    if (!utf8_is_valid(text)) {
        trap("text is not valid UTF-8", site);
    }
    return text;
}

} // namespace carven::runtime
