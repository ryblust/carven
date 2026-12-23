#include "arguments.hpp"

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <vector>

extern "C" auto count_digits(const std::uint8_t*, std::size_t) noexcept -> std::size_t;
extern "C" auto count_floats(const float*, std::size_t, float) noexcept -> std::size_t;
extern "C" auto score_tags(const std::uint8_t*, std::size_t) noexcept -> std::size_t;

template<typename Work>
auto measure(std::uint64_t count, Work work) -> void {
    std::uint64_t checksum = 0;
    const auto start = products::Clock::now();
    for (std::uint64_t index = 0; index < count; ++index) {
        checksum += work();
    }
    products::report(start, count, checksum);
}

auto main(int argc, char** argv) -> int {
    if (argc != 3) {
        return 2;
    }
    const auto name = std::string_view(argv[1]);
    const auto count = products::count(argv[2]);
    if (name == "count_floats_4099") {
        std::vector<float> values(4100);
        for (std::size_t index = 0; index < 4099; ++index) {
            values[index + 1] = static_cast<float>((index * 17 + 5) % 101);
        }
        measure(count, [&] { return count_floats(values.data() + 1, 4099, 50.5f); });
        return 0;
    }
    const auto control = name == "match_bytes_1024";
    const auto length = control ? 1024
                     : name == "count_digits_33" ? 33
                     : name == "count_digits_65536" ? 65536 : 0;
    if (!length) {
        return 2;
    }
    const auto offset = control ? 0u : 1u;
    std::vector<std::uint8_t> values(static_cast<std::size_t>(length) + offset);
    std::uint32_t state = 1729;
    for (std::size_t index = offset; index < values.size(); ++index) {
        state = state * 1664525u + 1013904223u;
        values[index] = static_cast<std::uint8_t>(state >> 24);
        if (control) {
            values[index] &= 7;
        }
    }
    if (control) {
        measure(count, [&] { return score_tags(values.data(), length); });
    } else {
        measure(count, [&] { return count_digits(values.data() + 1, length); });
    }
    return 0;
}
