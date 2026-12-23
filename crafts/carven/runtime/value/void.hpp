#pragma once

#include <type_traits>
#include <utility>

namespace carven::runtime {

// Object storage for the source language's zero-information value. Callable
// completion ABIs continue to use native void.
struct Void final {
    auto operator==(const Void&) const noexcept -> bool = default;
};

auto carven_inline_value(Void*) noexcept -> std::true_type;

template<typename Result>
using NativeValue = std::conditional_t<std::is_void_v<Result>, Void, Result>;

// Native result types may remain delegated until C++ compilation. Execute the
// selected expression once, preserving references and direct value construction.
template<typename Factory>
constexpr auto materialize_native(Factory&& factory) noexcept
    -> NativeValue<std::invoke_result_t<Factory&&>> {
    if constexpr (std::is_void_v<std::invoke_result_t<Factory&&>>) {
        std::forward<Factory>(factory)();
        return {};
    } else {
        return std::forward<Factory>(factory)();
    }
}

// A discarded reference still initializes the source language's value.
// The full expression already owns any prvalue through the end of the call.
template<typename Factory>
constexpr void discard_native(Factory&& factory) noexcept {
    using Result = std::invoke_result_t<Factory&&>;
    if constexpr (std::is_reference_v<Result>) {
        [[maybe_unused]] const std::remove_cvref_t<Result> value = std::forward<Factory>(factory)();
    } else {
        static_cast<void>(std::forward<Factory>(factory)());
    }
}

namespace detail {

// Contextual conversion must keep C++ list-initialization's narrowing checks.
template<typename Target, bool Braced, typename Value>
constexpr auto convert_scalar(Value&& value) noexcept -> Target {
    if constexpr (Braced) {
        return Target{std::forward<Value>(value)};
    } else {
        return static_cast<Target>(std::forward<Value>(value));
    }
}

} // namespace detail

// A binding to the result member extends the whole temporary's lifetime.
// Preserve class destruction and rvalue overloads, even for trivial classes.
template<typename Target, bool Copy = false, bool Braced = false, bool Owned = false, typename Factory>
constexpr auto convert_native(Factory&& factory) noexcept {
    using Source = std::remove_cvref_t<std::invoke_result_t<Factory&&>>;
    // A previously owned operand undergoes conversion as an xvalue. A
    // class constructor can retain its address or distinguish its category.
    if constexpr (std::is_scalar_v<Source> && (!Owned || std::is_scalar_v<Target>)) {
        struct Result {
            Target value;
        };
        return Result{detail::convert_scalar<Target, Braced>(std::forward<Factory>(factory)())};
    } else {
        struct Result {
            Source source;
            Target value = detail::convert_scalar<Target, Braced>(static_cast<Source&&>(source));
        };
        if constexpr (Copy) {
            return Result{static_cast<const Source&>(std::forward<Factory>(factory)())};
        } else {
            return Result{std::forward<Factory>(factory)()};
        }
    }
}

} // namespace carven::runtime
