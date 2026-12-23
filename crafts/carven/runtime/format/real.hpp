#pragma once

#include <charconv>
#include <cmath>
#include <exception>
#include <limits>
#include <string_view>

namespace carven::runtime::detail {

// The sink borrows the spelling only for the duration of its call.
template<typename Float, typename Write>
auto write_shortest_real(Float value, Write write) noexcept -> void {
    if (!std::isfinite(value)) {
        const auto text = std::string_view(std::isinf(value) ? "-inf" : "-nan");
        write(text.substr(std::signbit(value) ? 0 : 1));
        return;
    }
    char buffer[std::numeric_limits<Float>::max_exponent10 + 32];
    const auto result = std::to_chars(buffer, buffer + sizeof(buffer), value);
    if (result.ec != std::errc()) {
        std::terminate();
    }
    write(std::string_view(buffer, result.ptr));
}

} // namespace carven::runtime::detail
