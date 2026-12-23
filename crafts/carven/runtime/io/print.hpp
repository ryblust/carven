#pragma once

#include <carven/runtime/format/real.hpp>

#include <cstdio>
#include <exception>
#include <string_view>

namespace carven::runtime {

inline auto standard_output() noexcept -> std::FILE* { return stdout; }

inline auto standard_error() noexcept -> std::FILE* { return stderr; }

// The host borrows a sink only during a synchronous call.
class PrintCapture final {
    using Write = void (*)(void*, bool, std::string_view) noexcept;

    inline static thread_local const PrintCapture* active = nullptr;
    const PrintCapture* previous;
    void* context;
    Write sink;

public:
    PrintCapture(void* context, Write sink) noexcept
        : previous(active), context(context), sink(sink) {
        active = this;
    }

    PrintCapture(const PrintCapture&) = delete;
    auto operator=(const PrintCapture&) -> PrintCapture& = delete;

    ~PrintCapture() noexcept { active = previous; }

    static auto route(std::FILE* stream, std::string_view text) noexcept -> bool {
        if (active == nullptr) {
            return false;
        }
        active->sink(active->context, stream == standard_error(), text);
        return true;
    }
};

namespace detail {

inline auto print_bytes(std::FILE* stream, std::string_view text) noexcept -> void {
    if (text.empty() || PrintCapture::route(stream, text)) {
        return;
    }
    if (std::fwrite(text.data(), 1, text.size(), stream) != text.size()) {
        std::terminate();
    }
}

inline auto print_character(int value, std::FILE* stream) noexcept -> void {
    const auto byte = static_cast<char>(value);
    print_bytes(stream, std::string_view(&byte, 1));
}

inline auto print_real(std::FILE* stream, double value) noexcept -> void {
    write_shortest_real(value, [stream](std::string_view text) noexcept {
        print_bytes(stream, text);
    });
}

template<bool Newline, typename First, typename... Rest>
auto print_values(std::FILE* stream, const First& first, const Rest&... rest) noexcept -> void {
    detail::print_bytes(stream, first);
    ((detail::print_bytes(stream, " "), detail::print_bytes(stream, rest)), ...);
    if constexpr (Newline) {
        detail::print_bytes(stream, "\n");
    }
}

} // namespace detail

template<typename First, typename... Rest>
auto print(const First& first, const Rest&... rest) noexcept -> void {
    detail::print_values<false>(standard_output(), first, rest...);
}

template<typename First, typename... Rest>
auto println(const First& first, const Rest&... rest) noexcept -> void {
    detail::print_values<true>(standard_output(), first, rest...);
}

inline auto println() noexcept -> void {
    println(std::string_view());
}

template<typename First, typename... Rest>
auto eprint(const First& first, const Rest&... rest) noexcept -> void {
    detail::print_values<false>(standard_error(), first, rest...);
}

template<typename First, typename... Rest>
auto eprintln(const First& first, const Rest&... rest) noexcept -> void {
    detail::print_values<true>(standard_error(), first, rest...);
}

inline auto eprintln() noexcept -> void {
    eprintln(std::string_view());
}

} // namespace carven::runtime
