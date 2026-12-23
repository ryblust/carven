#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

namespace cstring_fixture {

inline const char* saved = nullptr;

template<typename T>
inline auto exact_value(T&& actual) noexcept -> bool {
    static_assert(std::is_same_v<std::remove_cvref_t<T>, const char*>);
    return std::forward<T>(actual)[0] == '\0';
}

inline auto remember(const char* value) noexcept -> void { saved = value; }

inline auto retained(const char* value) noexcept -> bool {
    return saved == value
        && static_cast<unsigned char>(saved[0]) == 0xe4
        && static_cast<unsigned char>(saved[1]) == 0xbd
        && static_cast<unsigned char>(saved[2]) == 0xa0
        && static_cast<unsigned char>(saved[3]) == 0xe5
        && static_cast<unsigned char>(saved[4]) == 0xa5
        && static_cast<unsigned char>(saved[5]) == 0xbd
        && saved[6] == '\n'
        && saved[7] == '\0';
}

} // namespace cstring_fixture
