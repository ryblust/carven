#pragma once

#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace products {

using Clock = std::chrono::steady_clock;

inline auto count(std::string_view text) -> std::uint64_t {
    std::uint64_t result = 0;
    const auto begin = text.data();
    const auto end = begin + text.size();
    const auto parsed = std::from_chars(begin, end, result);
    if (parsed.ec != std::errc{} || parsed.ptr != end || result == 0) {
        std::abort();
    }
    return result;
}

inline auto report(Clock::time_point start, std::uint64_t count, std::uint64_t checksum) -> void {
    const auto elapsed =
        std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count();
    std::printf("%llu %lld %llu\n", static_cast<unsigned long long>(count),
                static_cast<long long>(elapsed), static_cast<unsigned long long>(checksum));
}

} // namespace products
