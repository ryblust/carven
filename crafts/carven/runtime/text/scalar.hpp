#pragma once

#include <carven/runtime/diagnostics/trap.hpp>

#include <array>
#include <cstddef>
#include <span>

namespace carven::runtime {

struct DecodedUTF8 final {
    char32_t scalar;
    std::size_t width;
};

// Requires nonempty, valid UTF-8 input.
constexpr auto decode_valid_utf8(std::span<const char> nonempty_bytes) noexcept -> DecodedUTF8 {
    const auto first = static_cast<unsigned char>(nonempty_bytes.front());
    if (first < 0x80) {
        return {.scalar = static_cast<char32_t>(first), .width = 1};
    }
    const auto second = static_cast<unsigned char>(nonempty_bytes[1]);
    if (first <= 0xdf) {
        return {
            .scalar = static_cast<char32_t>(((first & 0x1fu) << 6) | (second & 0x3fu)),
            .width = 2,
        };
    }
    const auto third = static_cast<unsigned char>(nonempty_bytes[2]);
    if (first <= 0xef) {
        return {
            .scalar = static_cast<char32_t>(
                ((first & 0x0fu) << 12) | ((second & 0x3fu) << 6) | (third & 0x3fu)
            ),
            .width = 3,
        };
    }
    const auto fourth = static_cast<unsigned char>(nonempty_bytes[3]);
    return {
        .scalar = static_cast<char32_t>(
            ((first & 0x07u) << 18) | ((second & 0x3fu) << 12) | ((third & 0x3fu) << 6)
            | (fourth & 0x3fu)
        ),
        .width = 4,
    };
}

struct EncodedUTF8 final {
    std::array<char, 4> bytes;
    std::size_t width;
};

// Requires a Unicode scalar value.
constexpr auto encode_valid_utf8(char32_t scalar) noexcept -> EncodedUTF8 {
    auto bytes = std::array<char, 4>();
    auto width = std::size_t {0};
    if (scalar < 0x80) {
        bytes[0] = static_cast<char>(scalar);
        width = 1;
    } else if (scalar < 0x800) {
        bytes[0] = static_cast<char>(0xc0u | (scalar >> 6));
        bytes[1] = static_cast<char>(0x80u | (scalar & 0x3fu));
        width = 2;
    } else if (scalar < 0x10000) {
        bytes[0] = static_cast<char>(0xe0u | (scalar >> 12));
        bytes[1] = static_cast<char>(0x80u | ((scalar >> 6) & 0x3fu));
        bytes[2] = static_cast<char>(0x80u | (scalar & 0x3fu));
        width = 3;
    } else {
        bytes[0] = static_cast<char>(0xf0u | (scalar >> 18));
        bytes[1] = static_cast<char>(0x80u | ((scalar >> 12) & 0x3fu));
        bytes[2] = static_cast<char>(0x80u | ((scalar >> 6) & 0x3fu));
        bytes[3] = static_cast<char>(0x80u | (scalar & 0x3fu));
        width = 4;
    }
    return {.bytes = bytes, .width = width};
}

constexpr auto valid_scalar(char32_t value) noexcept -> bool {
    return value <= 0x10ffff && (value < 0xd800 || value > 0xdfff);
}

// Validates an external value before it becomes a Carven char.
constexpr auto checked_unicode_scalar(char32_t value, SourceSite site) noexcept -> char32_t {
    if (!valid_scalar(value)) {
        trap("value is not a Unicode scalar value", site);
    }
    return value;
}

} // namespace carven::runtime
