#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>

namespace carven::runtime {

class String;

}

namespace carven::evaluation::native {

inline auto real_bits(double value) noexcept -> std::uint64_t {
    return std::bit_cast<std::uint64_t>(value);
}

inline auto real64_from_bits(std::uint64_t bits) noexcept -> double {
    return std::bit_cast<double>(bits);
}

inline auto real32_from_bits(std::uint32_t bits) noexcept -> float {
    return std::bit_cast<float>(bits);
}

inline auto real32_bits(float number) noexcept -> std::uint32_t {
    return std::bit_cast<std::uint32_t>(number);
}

auto format_real(
    bool single,
    std::uint64_t bits,
    std::uint32_t sign,
    bool alternate,
    std::int32_t precision,
    std::uint32_t presentation,
    std::size_t limit
) noexcept -> carven::runtime::String;

} // namespace carven::evaluation::native
