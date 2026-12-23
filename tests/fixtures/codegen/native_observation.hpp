#pragma once

#include <cstdint>
#include <format>
#include <string_view>

namespace native_observation {

struct Token {
    std::int32_t number;
};

struct Parcel {
    explicit Parcel(std::int32_t value) noexcept : number(value) {}
    Parcel(const Parcel&) = delete;
    Parcel(Parcel&&) noexcept = default;
    auto operator=(const Parcel&) -> Parcel& = delete;
    auto operator=(Parcel&&) noexcept -> Parcel& = default;

    std::int32_t number;
};

inline auto parcel(std::int32_t value) noexcept -> Parcel { return Parcel(value); }
inline auto category(const Parcel&) noexcept -> std::int32_t { return 1; }
inline auto category(Parcel&&) noexcept -> std::int32_t { return 2; }

// A trivial copy must not replace an observable rvalue construction.
struct Ticket {
    explicit Ticket(std::int32_t value) noexcept : number(value) {}
    Ticket(const Ticket&) = default;
    Ticket(Ticket&& other) noexcept : number(other.number + 1) {}

    std::int32_t number;
};

inline auto ticket(std::int32_t value) noexcept -> Ticket { return Ticket(value); }

// Inferred element conversion consumes the saved value, even when
// the producing C++ operation returned a reference.
struct Selected {
    Selected() = default;
    explicit Selected(std::int32_t&&) noexcept : number(2) {}
    explicit Selected(std::int32_t&) noexcept : number(3) {}
    std::int32_t number = 1;
};

inline auto first() noexcept -> Selected { return {}; }
inline auto second() noexcept -> std::int32_t& {
    static std::int32_t value = 0;
    return value;
}

struct Choice {
    constexpr operator Token() const& noexcept { return {11}; }
    constexpr operator Token() && noexcept { return {22}; }

    constexpr operator std::int32_t() const& noexcept { return 11; }
    constexpr operator std::int32_t() && noexcept { return 22; }
};

inline auto choice() noexcept -> Choice { return {}; }

struct Text {
    char bytes[3] = {'o', 'k', 0};
    operator std::string_view() const& noexcept { return "wrong"; }
    operator std::string_view() && noexcept { return {bytes, 2}; }
};

inline auto text() noexcept -> Text { return {}; }

struct Label {
    explicit Label(std::int32_t number) noexcept : number(number) {}
    Label(const Label&) = delete;
    Label(Label&&) = delete;

    std::int32_t number;

    auto operator[](const Label&) const noexcept -> const std::int32_t& { return number; }
    auto operator[](const Label&) noexcept -> std::int32_t& { return number; }

    friend auto operator==(const Label& label, std::int32_t number) noexcept -> bool {
        return label.number == number;
    }

    friend auto operator!=(const Label& label, std::int32_t number) noexcept -> bool {
        return label.number != number;
    }

    friend auto operator<(std::int32_t number, const Label& label) noexcept -> bool {
        return number < label.number;
    }
};

inline auto label() noexcept -> Label {
    return Label(42);
}

inline auto increment(std::int32_t& number) noexcept { ++number; }

inline auto order = 0;

inline auto visit(std::int32_t digit) noexcept -> std::int64_t {
    order = order * 10 + digit;
    return digit;
}

inline auto trace() noexcept -> std::int32_t {
    return order;
}

} // namespace native_observation

template<>
struct std::formatter<native_observation::Label> : std::formatter<std::string_view> {
    auto format(const native_observation::Label& label, std::format_context& context) const {
        return std::formatter<std::string_view>::format(label.number == 42 ? "label" : "other", context);
    }
};
