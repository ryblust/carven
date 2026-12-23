#include "erased.hpp"

#include <charconv>
#include <chrono>
#include <cinttypes>
#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace {

constexpr Word salt = 0xd1b54a32d192ed03;

auto step(Word state, Word key) noexcept -> Word {
    const auto mixed = state ^ key;
    return (mixed ^ (mixed >> 23)) * 0x9e3779b185ebca87 + 0x632be59bd9b4e019;
}

auto named(Word state) noexcept -> Word {
    return step(state, salt);
}

template<typename Callable>
auto loop(const Callable& callback, Word count, Word seed) noexcept -> Word {
    auto state = seed;
    for (Word index = 0; index < count; ++index) {
        state = callback(state);
    }
    return state;
}

auto success(Result result) noexcept -> Word {
    if (result.is_stopped()) {
        std::abort();
    }
    return result.success_if()->value;
}

auto parse(std::string_view text) -> Word {
    auto value = Word {0};
    const auto begin = text.data();
    const auto end = begin + text.size();
    const auto parsed = std::from_chars(begin, end, value);
    if (parsed.ec != std::errc {} || parsed.ptr != end) {
        std::abort();
    }
    return value;
}

auto run(std::string_view name, Word count, Word seed) -> Word {
    if (name == "direct_named") {
        auto state = seed;
        for (Word index = 0; index < count; ++index) {
            state = named(state);
        }
        return state;
    }
    if (name == "known_named") {
        const auto callback = &named;
        return loop(callback, count, seed);
    }
    if (name == "known_view") {
        const auto callback = Callback {&named};
        return loop([&](Word state) { return success(callback(state)); }, count, seed);
    }
    if (name == "direct_closure") {
        const auto callback = [key = salt](Word state) noexcept { return step(state, key); };
        return loop(callback, count, seed);
    }
    if (name == "erased_named") {
        return success(erased(Callback {&named}, count, seed));
    }
    if (name == "erased_closure") {
        const auto callback = [key = salt](Word state) noexcept { return step(state, key); };
        return success(erased(Callback {callback}, count, seed));
    }
    std::abort();
}

} // namespace

auto main(int argc, char** argv) -> int {
    if (argc != 4) {
        return 2;
    }
    const auto count = parse(argv[2]);
    const auto seed = parse(argv[3]);
    const auto started = std::chrono::steady_clock::now();
    const auto checksum = run(argv[1], count, seed);
    const auto elapsed = std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now() - started
    ).count();
    std::printf(
        "%" PRIu64 " %" PRId64 " %" PRIu64 "\n",
        count,
        static_cast<std::int64_t>(elapsed),
        checksum
    );
}
