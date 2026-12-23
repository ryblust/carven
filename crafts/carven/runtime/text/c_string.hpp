#pragma once

#include <cstddef>

namespace carven::runtime::detail {

using CString = const char*;

template<std::size_t N>
struct CStringBytes final {
    char bytes[N];

    constexpr CStringBytes(const char (&text)[N]) noexcept : bytes{} {
        for (std::size_t i = 0; i < N; ++i) {
            bytes[i] = text[i];
        }
    }
};

// The template parameter object has static storage and one address for every
// copy of the same decoded byte sequence in the linkage domain.
template<CStringBytes Text>
constexpr auto c_string() noexcept -> CString {
    return Text.bytes;
}

} // namespace carven::runtime::detail
