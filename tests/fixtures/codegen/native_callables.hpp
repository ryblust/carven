#pragma once

#include <carven/runtime/call/callable.hpp>
#include <carven/runtime/value/outcome.hpp>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <source_location>
#include <string_view>

namespace carven::api::tests::fixtures::codegen::native_callables {
auto callback_stop() noexcept -> carven::runtime::Outcome<void>;
auto clock_ordered() noexcept -> bool;
}

namespace native_callables {

using carven::runtime::FunctionRef;
using carven::runtime::Outcome;
using IntegerCallback = FunctionRef<Outcome<std::int32_t>(std::int32_t) noexcept>;
using WriteCallback = FunctionRef<Outcome<void>(std::int32_t&) noexcept>;
using StopCallback = FunctionRef<Outcome<void>() noexcept>;

inline auto same_return_site(bool remember,
    std::source_location site = std::source_location::current()) noexcept -> bool {
    static std::string_view first;
    const auto current = std::string_view(site.function_name());
    if (remember) {
        first = current;
        return !first.empty();
    }
    return !first.empty() && current == first;
}

struct TrackedMember {
    inline static std::int32_t moves = 0;
    std::int32_t value;

    explicit TrackedMember(std::int32_t initial) noexcept : value(initial) {}
    TrackedMember(const TrackedMember&) noexcept = default;
    TrackedMember(TrackedMember&& other) noexcept : value(other.value) { ++moves; }
    auto operator=(const TrackedMember&) noexcept -> TrackedMember& = default;
    auto operator=(TrackedMember&&) noexcept -> TrackedMember& = default;
};

inline auto tracked_member() noexcept -> TrackedMember { return TrackedMember(42); }
inline auto member_moves() noexcept -> std::int32_t { return TrackedMember::moves; }

inline auto raw(std::int32_t value) noexcept -> std::int32_t {
    return value + 1;
}

inline auto observe_clock() noexcept -> void {
    if (!carven::api::tests::fixtures::codegen::native_callables::clock_ordered()) {
        std::abort();
    }
}

inline auto forward(IntegerCallback callback, std::int32_t value) noexcept {
    return callback(value);
}

inline auto forward_void(WriteCallback callback) noexcept {
    auto value = std::int32_t{5};
    auto result = callback(value);
    if (result.success_if() != nullptr && value != 7) {
        std::abort();
    }
    return result;
}

template<typename Callback>
inline auto forward_failure(Callback callback, std::int32_t value) noexcept {
    return callback(value);
}

struct Cleanup {
    bool native;

    explicit Cleanup(bool native) noexcept : native(native) {}
    Cleanup(const Cleanup&) = delete;
    Cleanup(Cleanup&&) = delete;

    ~Cleanup() { std::puts(native ? "native cleanup" : "source cleanup"); }
};

inline auto forward_stop(StopCallback callback) noexcept -> Outcome<void> {
    const auto cleanup = Cleanup(true);
    return callback();
}

inline auto forward_export() noexcept -> Outcome<void> {
    const auto cleanup = Cleanup(true);
    return carven::api::tests::fixtures::codegen::native_callables::callback_stop();
}

inline auto request_stop() noexcept -> Outcome<void> {
    std::puts("request stop");
    return Outcome<void>::stopped();
}

} // namespace native_callables
