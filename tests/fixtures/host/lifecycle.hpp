#pragma once

#include "../../../src/evaluation/native/execution.hpp"

#include <carven/std/providers/ownership.hpp>

#include <cstdint>
#include <memory>
#include <utility>

namespace carven::testing::fixtures::lifecycle {

inline auto live_values = std::int32_t(0);
inline auto effects = std::int32_t(0);

class Tracked final {
    bool active = true;

public:
    std::int32_t value;

    explicit Tracked(std::int32_t value) noexcept
        : value(value) {
        ++live_values;
    }

    Tracked(const Tracked& other) noexcept
        : value(other.value) {
        ++live_values;
    }

    Tracked(Tracked&& other) noexcept
        : active(std::exchange(other.active, false)),
          value(other.value) {}

    auto operator=(const Tracked& other) noexcept -> Tracked& {
        if (this != std::addressof(other)) {
            if (!active) {
                active = true;
                ++live_values;
            }
            value = other.value;
        }
        return *this;
    }

    auto operator=(Tracked&& other) noexcept -> Tracked& {
        if (this != std::addressof(other)) {
            if (active) {
                --live_values;
            }
            active = std::exchange(other.active, false);
            value = other.value;
        }
        return *this;
    }

    ~Tracked() noexcept {
        if (active) {
            --live_values;
        }
    }

    auto add(std::int32_t amount) noexcept -> void { value += amount; }
};

inline auto make(std::int32_t value) noexcept -> Tracked {
    return Tracked(value);
}

inline auto live() noexcept -> std::int32_t {
    return live_values;
}

inline auto same(const Tracked& first, const Tracked& second) noexcept -> bool {
    return std::addressof(first) == std::addressof(second);
}

inline auto effect() noexcept -> std::size_t {
    ++effects;
    return 2;
}

inline auto effect_count() noexcept -> std::int32_t {
    return effects;
}

} // namespace carven::testing::fixtures::lifecycle

namespace carven::standard::native {

template<>
struct Payload<carven::testing::fixtures::lifecycle::Tracked> {
    static constexpr auto supported = true;
    static constexpr auto variable = false;

    static auto current(const carven::testing::fixtures::lifecycle::Tracked&) noexcept
        -> std::size_t {
        return 0;
    }

    static auto clone(const carven::testing::fixtures::lifecycle::Tracked&) noexcept
        -> std::size_t {
        return 0;
    }
};

} // namespace carven::standard::native

#include "../../../src/evaluation/native/binding.hpp"

namespace carven::testing::fixtures::lifecycle {

inline auto catalog() noexcept -> carven::evaluation::native::Catalog {
    auto builder = carven::evaluation::native::CatalogBuilder();
    builder.operation<&make>("carven::testing::fixtures::lifecycle::make", false, true);
    builder.operation<&live>("carven::testing::fixtures::lifecycle::live", false, true);
    builder.operation<&same>("carven::testing::fixtures::lifecycle::same", false, true);
    builder.operation<&effect>("carven::testing::fixtures::lifecycle::effect", true, true);
    builder.operation<&Tracked::value>(
        "carven::testing::fixtures::lifecycle::Tracked::value",
        false,
        true
    );
    builder.operation<&Tracked::add>(
        "carven::testing::fixtures::lifecycle::Tracked::add",
        false,
        true
    );
    builder.conversion<Tracked, Tracked>("carven::testing::fixtures::lifecycle::Tracked");
    builder.conversion<std::int32_t, std::int32_t>({});
    builder.conversion<std::uint64_t, std::uint64_t>({});
    builder.conversion<bool, bool>({});
    return std::move(builder).finish();
}

} // namespace carven::testing::fixtures::lifecycle
