#pragma once

#include <filesystem>
#include <string>
#include <string_view>

namespace carven::standard::process::detail {

inline auto path_from_utf8(std::string_view value) noexcept -> std::filesystem::path {
    return std::filesystem::path(std::u8string(value.begin(), value.end()));
}

} // namespace carven::standard::process::detail
