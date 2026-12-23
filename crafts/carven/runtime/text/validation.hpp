#pragma once

#include <cstddef>
#include <string_view>

namespace carven::runtime::detail {

constexpr auto utf8_scalar_is_valid(std::string_view text) noexcept -> bool {
    auto offset = std::size_t {0};
    while (offset < text.size()) {
        const auto first = static_cast<unsigned char>(text[offset]);
        if (first < 0x80) {
            ++offset;
            continue;
        }
        const auto continuation = [&](std::size_t index) constexpr noexcept {
            return index < text.size()
                && (static_cast<unsigned char>(text[index]) & 0xc0u) == 0x80u;
        };
        if (first >= 0xc2 && first <= 0xdf) {
            if (!continuation(offset + 1)) {
                return false;
            }
            offset += 2;
            continue;
        }
        if (first >= 0xe0 && first <= 0xef) {
            if (!continuation(offset + 1) || !continuation(offset + 2)) {
                return false;
            }
            const auto second = static_cast<unsigned char>(text[offset + 1]);
            if ((first == 0xe0 && second < 0xa0) || (first == 0xed && second >= 0xa0)) {
                return false;
            }
            offset += 3;
            continue;
        }
        if (first >= 0xf0 && first <= 0xf4) {
            if (!continuation(offset + 1)
                || !continuation(offset + 2)
                || !continuation(offset + 3)) {
                return false;
            }
            const auto second = static_cast<unsigned char>(text[offset + 1]);
            if ((first == 0xf0 && second < 0x90) || (first == 0xf4 && second >= 0x90)) {
                return false;
            }
            offset += 4;
            continue;
        }
        return false;
    }
    return true;
}

} // namespace carven::runtime::detail
