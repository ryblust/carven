#pragma once

#include <carven/runtime/format/real.hpp>
#include <carven/runtime/numeric/numeric.hpp>
#include <carven/runtime/text/utf8.hpp>
#include <carven/runtime/text/value.hpp>
#include <carven/runtime/value/void.hpp>

#include <array>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <functional>
#include <initializer_list>
#include <limits>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace carven::runtime {

// Synchronous writes into a borrowed String with owned storage. Inputs must not
// overlap it. Validate the completed bytes before exposing the String when their
// UTF-8 validity is unknown. Bounds describe only the prepared fragments.
class FormatWriter final {
public:
    explicit FormatWriter(String& destination) noexcept
        : storage(destination.owned()) {}

    // Prefer the original writes when this library cannot prove that a fresh
    // String must allocate from the fixed part of the result alone.
    template<std::size_t LiteralBytes, typename Storage = std::string>
    static consteval auto should_reserve_text() noexcept -> bool {
        if constexpr (requires { typename std::bool_constant<(LiteralBytes > Storage{}.capacity())>; }) {
            return LiteralBytes > Storage{}.capacity();
        }
        return false;
    }

    // Views borrow the staged source operands. Grow only the fresh output.
    static auto concatenate(std::initializer_list<std::string_view> parts) noexcept -> String {
        String result;
        FormatWriter writer(result);
        const auto size = text_size(parts, writer.storage.max_size());
        writer.reserve(size, size);
        for (const auto part : parts) {
            writer.append(part);
        }
        writer.validate();
        return result;
    }

    static auto append_concatenated(
        String& destination, std::initializer_list<std::string_view> parts
    ) noexcept -> void {
        const auto size = text_size(parts, std::string{}.max_size());

        const auto current = destination.as_str();
        const auto before = std::less<const char*>{};
        for (const auto part : parts) {
            if (part.empty()) {
                continue;
            }
            // The owned byte at data() + size() is the terminator.
            const auto overlaps = current.data() != nullptr
                && !before(current.data() + current.size(), part.data())
                && before(current.data(), part.data() + part.size());
            // Borrowed views may overlap the receiver or together encode a
            // single code point. Preserve the buffered validation for both.
            if (overlaps || !utf8_is_valid(part)) {
                destination.append(concatenate(parts).as_str());
                return;
            }
        }

        FormatWriter writer(destination, size, size);
        for (const auto part : parts) {
            writer.append(part);
        }
    }

    FormatWriter(String& destination, std::size_t minimum_size, std::size_t maximum_size) noexcept
        : FormatWriter(destination) {
        reserve(minimum_size, maximum_size);
    }

    // Carven observes dynamic text only after all source operands complete.
    // Bounds cover other fragments; supplied lengths are exact byte counts.
    FormatWriter(
        String& destination,
        std::size_t minimum_size,
        std::size_t maximum_size,
        std::initializer_list<std::size_t> text_sizes
    ) noexcept
        : FormatWriter(destination) {
        const auto available = storage.max_size() - storage.size();
        for (const auto size : text_sizes) {
            if (size > available || minimum_size > available - size) {
                std::terminate();
            }
            minimum_size += size;
            maximum_size = maximum_size > available - size ? available : maximum_size + size;
        }
        reserve(minimum_size, maximum_size);
    }

    auto append(std::string_view text) noexcept -> void { storage.append(text); }

    auto append(const String& text) noexcept -> void { append(text.as_str()); }

    auto append(Void) noexcept -> void { append("()"); }

    auto boolean(bool value) noexcept -> void { append(value ? "true" : "false"); }

    auto character(char32_t value) noexcept -> void {
        const auto encoded = encode_valid_utf8(value);
        append(std::string_view(encoded.bytes.data(), encoded.width));
    }

    template<int Base, bool Uppercase, bool ZeroPad, Integer Type>
    auto integer(Type value, std::size_t width) noexcept -> void {
        static_assert(Base == 2 || Base == 8 || Base == 10 || Base == 16);
        using Unsigned = std::make_unsigned_t<Type>;
        const auto negative = std::cmp_less(value, 0);
        const auto converted_value = static_cast<Unsigned>(value);
        const auto magnitude =
            negative ? static_cast<Unsigned>(Unsigned {0} - converted_value) : converted_value;
        std::array<char, std::numeric_limits<Unsigned>::digits> buffer;
        const auto converted =
            std::to_chars(buffer.data(), buffer.data() + buffer.size(), magnitude, Base);
        if (converted.ec != std::errc()) {
            std::terminate();
        }
        const auto digits = static_cast<std::size_t>(converted.ptr - buffer.data());
        if constexpr (Uppercase && Base == 16) {
            for (auto* cursor = buffer.data(); cursor != converted.ptr; ++cursor) {
                const auto byte = *cursor;
                *cursor = static_cast<char>(byte >= 'a' && byte <= 'f' ? byte - 'a' + 'A' : byte);
            }
        }
        const auto size = digits + static_cast<std::size_t>(negative);
        const auto padding = width > size ? width - size : 0;
        if constexpr (!ZeroPad) {
            storage.append(padding, ' ');
        }
        if (negative) {
            storage.push_back('-');
        }
        if constexpr (ZeroPad) {
            storage.append(padding, '0');
        }
        storage.append(buffer.data(), digits);
    }

    template<int Base, bool Uppercase, bool ZeroPad, Integer Type>
    auto integer_dynamic_width(Type value, std::int32_t width) noexcept -> void {
        if (width < 0) {
            std::terminate();
        }
        integer<Base, Uppercase, ZeroPad>(value, static_cast<std::size_t>(width));
    }

    template<typename Float>
    auto floating(Float value) noexcept -> void {
        static_assert(std::is_same_v<Float, float> || std::is_same_v<Float, double>);
        detail::write_shortest_real(value, [this](std::string_view text) noexcept {
            append(text);
        });
    }

    template<int Precision, typename Float>
    auto fixed(Float value) noexcept -> void {
        write_floating<std::chars_format::fixed, Precision>(value);
    }

    template<int Precision, typename Float>
    auto scientific(Float value) noexcept -> void {
        write_floating<std::chars_format::scientific, Precision>(value);
    }

    template<int Precision, typename Float>
    auto general(Float value) noexcept -> void {
        write_floating<std::chars_format::general, Precision>(value);
    }

    // The native formatting boundary validates the completed bytes.
    auto validate() const noexcept -> void {
        const auto size = storage.size();
        if (size >= sizeof(std::uint16_t) && size <= 2 * sizeof(std::uint32_t)) {
            const auto ascii = size <= 2 * sizeof(std::uint16_t)
                ? ascii_ends(storage.data(), size, std::uint16_t{0x8080u})
                : ascii_ends(storage.data(), size, std::uint32_t{0x80808080u});
            if (ascii) {
                return;
            }
        }
        checked_utf8(storage, SourceSite::native());
    }

private:
    template<typename Word>
    static auto ascii_ends(const char* bytes, std::size_t size, Word high_bits) noexcept -> bool {
        // Two possibly overlapping words cover every byte at the admitted sizes.
        Word first;
        Word last;
        std::memcpy(&first, bytes, sizeof(Word));
        std::memcpy(&last, bytes + (size - sizeof(Word)), sizeof(Word));
        return ((first | last) & high_bits) == 0;
    }

    static auto text_size(
        std::initializer_list<std::string_view> parts, std::size_t limit
    ) noexcept -> std::size_t {
        std::size_t size = 0;
        for (const auto part : parts) {
            if (part.size() > limit - size) {
                std::terminate();
            }
            size += part.size();
        }
        return size;
    }

    template<std::chars_format Format, int Precision, typename Float>
    auto write_floating(Float value) noexcept -> void {
        static_assert(std::is_same_v<Float, float> || std::is_same_v<Float, double>);
        static_assert(Precision >= 0 && Precision <= 256);
        // Includes the largest fixed integer part, fractional digits, sign and exponent.
        std::array<char, std::numeric_limits<Float>::max_exponent10 + Precision + 32> buffer;
        const auto converted =
            std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, Format, Precision);
        if (converted.ec != std::errc()) {
            std::terminate();
        }
        storage.append(buffer.data(), static_cast<std::size_t>(converted.ptr - buffer.data()));
    }

    auto reserve(std::size_t minimum_size, std::size_t maximum_size) noexcept -> void {
        const auto available = storage.max_size() - storage.size();
        if (minimum_size > available) {
            std::terminate();
        }
        // Reserve the bound only when growth is certain. A large type bound
        // alone must not force short results out of existing storage.
        if (minimum_size > storage.capacity() - storage.size()) {
            const auto capacity = maximum_size < available ? maximum_size : available;
            storage.reserve(storage.size() + capacity);
        }
    }

    std::string& storage;
};

} // namespace carven::runtime
