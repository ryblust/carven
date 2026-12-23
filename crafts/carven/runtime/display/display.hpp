#pragma once

#include <carven/runtime/display/text.hpp>
#include <carven/runtime/format/format.hpp>
#include <carven/runtime/format/real.hpp>
#include <carven/runtime/text/scalar.hpp>
#include <carven/runtime/value/stateless.hpp>

#include <charconv>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace carven::runtime {

// A bounded logical display. Only C string pointers are read as text;
// user formatters are never invoked.
class DisplayWriter final {
public:
    auto text(std::string_view value) noexcept -> void { buffer.text(value); }

    auto quoted(std::string_view value, bool character_literal) noexcept -> void {
        buffer.quoted(value, character_literal);
    }

    template<typename T>
    auto scalar(const T& value, std::size_t depth) noexcept -> void {
        if (truncate_at_limit(depth)) {
            return;
        }
        if constexpr (std::is_same_v<T, Void>) {
            text("()");
        } else if constexpr (std::is_same_v<T, std::string_view>) {
            quoted(value, false);
        } else if constexpr (std::is_same_v<T, String>) {
            quoted(value.as_str(), false);
        } else if constexpr (std::is_same_v<T, const char*> || std::is_same_v<T, char*>) {
            if (value == nullptr) {
                text("nullptr");
            } else {
                quoted(value, false);
            }
        } else if constexpr (std::is_same_v<T, char32_t>) {
            const auto encoded = encode_valid_utf8(value);
            quoted(std::string_view(encoded.bytes.data(), encoded.width), true);
        } else if constexpr (std::is_same_v<std::remove_cv_t<T>, bool>) {
            text(value ? "true" : "false");
        } else if constexpr (std::is_same_v<std::remove_cv_t<T>, char>) {
            const auto byte = static_cast<char>(value);
            text(std::string_view(&byte, 1));
        } else if constexpr (std::is_same_v<T, char8_t>
                             || std::is_same_v<T, char16_t>
                             || std::is_same_v<T, wchar_t>) {
            integer(+value);
        } else if constexpr (std::is_integral_v<T>
                             && std::numeric_limits<T>::digits <= 64) {
            integer(value);
        } else if constexpr (std::is_same_v<T, float> || std::is_same_v<T, double>) {
            detail::write_shortest_real(value, [this](std::string_view spelling) noexcept {
                text(spelling);
            });
        } else if constexpr (std::is_arithmetic_v<T>) {
            // Retain the library's conversion for long double and extended numbers.
            text(std::format("{}", carven::runtime::format_argument(value)));
        } else if constexpr (std::is_pointer_v<T> && std::is_convertible_v<T, const void*>) {
            if (value == nullptr) {
                text("nullptr");
            } else {
                pointer(static_cast<const void*>(value));
            }
        } else {
            text("<opaque>");
        }
    }

    template<typename Range, typename Emit>
    // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward): Repeated calls borrow the same emitter as an lvalue.
    auto sequence(const Range& value, Emit&& emit, std::size_t depth) noexcept -> void {
        if (truncate_at_limit(depth)) {
            return;
        }
        text("[");
        auto count = std::size_t {0};
        for (const auto& element : value) {
            line(depth + 1);
            if (count == element_limit) {
                text("...,");
                break;
            }
            std::invoke(emit, *this, element, depth + 1);
            text(",");
            ++count;
            if (buffer.truncated()) {
                break;
            }
        }
        if (count != 0) {
            line(depth);
        }
        text("]");
    }

    template<typename Range, typename Emit>
    // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward): Both endpoints borrow the same emitter as an lvalue.
    auto range(const Range& value, Emit&& emit, std::size_t depth) noexcept -> void {
        if (truncate_at_limit(depth)) {
            return;
        }
        std::invoke(emit, *this, value.first, depth + 1);
        text(value.inclusive ? "..=" : "..");
        std::invoke(emit, *this, value.last, depth + 1);
    }

    auto result() const noexcept -> std::string_view { return buffer.result(); }

    auto take() && noexcept -> std::string { return std::move(buffer).take(); }

    // Writes the depth marker when this value cannot be expanded.
    auto truncate_at_limit(std::size_t depth) noexcept -> bool {
        if (depth >= depth_limit) {
            text("...");
            return true;
        }
        return false;
    }

    auto line(std::size_t depth) noexcept -> void { buffer.line(depth); }

private:
    auto number(const char* begin, std::to_chars_result converted) noexcept -> void {
        if (converted.ec != std::errc()) {
            std::terminate();
        }
        text(std::string_view(begin, converted.ptr));
    }

    template<typename Integer>
    auto integer(Integer value) noexcept -> void {
        char buffer[std::numeric_limits<Integer>::digits10 + 3];
        number(buffer, std::to_chars(buffer, buffer + sizeof(buffer), value));
    }

    auto pointer(const void* value) noexcept -> void {
        constexpr auto digits = std::numeric_limits<std::uintptr_t>::digits;
        char buffer[2 + (digits + 3) / 4];
        buffer[0] = '0';
        buffer[1] = 'x';
        number(
            buffer,
            std::to_chars(buffer + 2, buffer + sizeof(buffer), reinterpret_cast<std::uintptr_t>(value), 16)
        );
    }

    static constexpr auto depth_limit = std::size_t {8};
    static constexpr auto element_limit = std::size_t {64};

    DisplayText buffer;
};

struct ScalarDisplay final {
    template<typename T>
    auto operator()(DisplayWriter& writer, const T& value, std::size_t depth) const noexcept
        -> void {
        writer.scalar(value, depth);
    }
};

template<Stateless Emit>
struct SequenceDisplay final {
    template<typename Range>
    auto operator()(DisplayWriter& writer, const Range& value, std::size_t depth) const noexcept
        -> void {
        writer.sequence(value, stateless_value<Emit>, depth);
    }
};

template<Stateless Emit>
struct RangeDisplay final {
    template<typename Range>
    auto operator()(DisplayWriter& writer, const Range& value, std::size_t depth) const noexcept
        -> void {
        writer.range(value, stateless_value<Emit>, depth);
    }
};

template<typename T, typename Emit>
    requires std::invocable<Emit&, DisplayWriter&, const T&, std::size_t>
struct StructuralDisplay final {
    const T& value;
    Emit& emit;
};

// Borrows the value and emitter until synchronous consumption completes.
// Temporaries remain alive only through the enclosing full expression.
template<typename T, typename Emit>
    requires std::invocable<Emit&, DisplayWriter&, const T&, std::size_t>
// NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward): Retains an lvalue borrow, including temporaries consumed synchronously.
auto structural_display(const T& value, Emit&& emit) noexcept
    -> StructuralDisplay<T, std::remove_reference_t<Emit>> {
    return {.value = value, .emit = emit};
}

template<typename T, typename Emit>
auto display_text(const StructuralDisplay<T, Emit>& value) noexcept {
    if constexpr (std::is_same_v<T, const char*> || std::is_same_v<T, char*>) {
        // Top-level text is verbatim and is not bounded by structural display limits.
        return std::string_view(value.value == nullptr ? "nullptr" : value.value);
    } else {
        auto writer = DisplayWriter();
        std::invoke(value.emit, writer, value.value, std::size_t {0});
        return std::move(writer).take();
    }
}

} // namespace carven::runtime
