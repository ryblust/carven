#pragma once

#include <carven/runtime/simd/simd.hpp>
#include <carven/runtime/text/validation.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string_view>

namespace carven::runtime::detail {

// Each block compares continuation bytes with the lead bytes that require them.
// The preceding block supplies up to three bytes of context. Special second-byte
// bounds exclude overlong encodings, surrogates, and values above U+10FFFF.
template<typename Bytes>
auto utf8_blocks_are_valid(std::string_view text) noexcept -> bool {
    constexpr auto byte = [](std::uint8_t value) noexcept {
        return Bytes::splat(value);
    };
    auto previous = byte(0);
    auto offset = std::size_t {0};
    while (text.size() - offset >= 32) {
        auto storage = std::array<std::uint8_t, 32>();
        // The loop proves this complete object-representation copy readable.
        // No pointer cast, padding read, or reporting operation is needed.
        std::memcpy(storage.data(), text.data() + offset, storage.size());
        const auto current = Bytes::from_array(storage);
        if (((previous | current) >= byte(0x80)).any()) {
            const auto prev1 = previous.template extract<31>(current);
            const auto prev2 = previous.template extract<30>(current);
            const auto prev3 = previous.template extract<29>(current);
            const auto continuation = (current & byte(0xc0)) == byte(0x80);
            const auto required =
                (prev1 >= byte(0xc0)) | (prev2 >= byte(0xe0)) | (prev3 >= byte(0xf0));
            const auto invalid_lead = (current >= byte(0xc0)) & (current < byte(0xc2));
            const auto invalid_second = ((prev1 == byte(0xe0)) & (current < byte(0xa0)))
                | ((prev1 == byte(0xed)) & (current >= byte(0xa0)))
                | ((prev1 == byte(0xf0)) & (current < byte(0x90)))
                | ((prev1 == byte(0xf4)) & (current >= byte(0x90)));
            if (((continuation ^ required) | invalid_lead | (current >= byte(0xf5))
                 | invalid_second)
                    .any()) {
                return false;
            }
        }
        previous = current;
        offset += 32;
    }
    // Revisit at most one scalar so a sequence split at the last block boundary
    // is checked together with its tail, including a truncated final full block.
    if (offset != 0 && static_cast<unsigned char>(text[offset - 1]) >= 0x80) {
        --offset;
        while ((static_cast<unsigned char>(text[offset]) & 0xc0u) == 0x80u) {
            --offset;
        }
    }
    return utf8_scalar_is_valid(text.substr(offset));
}

} // namespace carven::runtime::detail
