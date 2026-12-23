#pragma once

#include <cstdint>
#include <memory>

namespace codegen_fixture {

inline auto alive = std::int32_t(0);

inline auto copies = 0;
inline auto order = 0;
inline bool trace = false;

struct Tracked final {
    std::int32_t value;

    explicit Tracked(std::int32_t initial) noexcept
        : value(initial) {
        ++alive;
    }

    Tracked(const Tracked& other) noexcept
        : value(other.value) {
        ++alive;
        ++copies;
    }

    Tracked(Tracked&& other) noexcept
        : value(other.value) {
        ++alive;
        other.value = -1;
    }

    ~Tracked() noexcept {
        if (trace && value > 0) order = order * 10 + value;
        --alive;
    }

    explicit operator std::int32_t() const& noexcept { return -1; }
    explicit operator std::int32_t() && noexcept { return value; }
};

inline auto borrow(const Tracked& item [[clang::lifetimebound]]) noexcept -> const Tracked& { return item; }

inline auto finish(const Tracked&, std::int32_t) noexcept -> Tracked { return Tracked(2); }

inline void begin_trace() noexcept {
    order = copies = 0;
    trace = true;
}

inline auto end_trace() noexcept -> std::int32_t {
    trace = false;
    return 100 * copies + order;
}

inline const Tracked* borrowed = nullptr;

inline auto make(std::int32_t value) noexcept -> Tracked {
    return Tracked(value);
}

inline auto remember(const Tracked& value) noexcept -> void {
    borrowed = std::addressof(value);
}

inline auto same(const Tracked& value) noexcept -> bool {
    return borrowed == std::addressof(value);
}

inline auto live_count() noexcept -> std::int32_t {
    return alive;
}

} // namespace codegen_fixture
