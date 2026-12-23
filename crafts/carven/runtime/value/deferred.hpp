#pragma once

#include <cassert>
#include <cstddef>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

namespace carven::runtime {

// The factory returns an exact prvalue. Keep its construction in the
// new-expression so even a non-copyable result needs no transfer object.
namespace detail {

// Scalar prvalues discard top-level cv. Class and reference results retain it.
template<typename T>
using FactoryResult = std::conditional_t<std::is_scalar_v<T>, std::remove_cv_t<T>, T>;

template<typename T, typename Factory>
auto construct_from(void* slot, Factory&& factory) noexcept -> T* {
    static_assert(std::is_same_v<std::invoke_result_t<Factory&&>, FactoryResult<T>>);
    return ::new (slot) T(std::forward<Factory>(factory)());
}

} // namespace detail

// All reads of the old owner finish before entry. Only a non-failing
// constructor over independent inputs can follow destruction.
template<typename T, typename Factory>
auto replace_from(T& owner, Factory factory) noexcept -> void {
    static_assert(std::is_nothrow_invocable_v<Factory>);
    auto* slot = std::addressof(owner);
    std::destroy_at(slot);
    detail::construct_from<T>(slot, std::move(factory));
}

// A reference borrows its owner; a value is constructed once in this storage.
// The caller retains any borrowed owner through the source cleanup boundary.
template<typename Result>
    requires (!std::is_void_v<Result>)
class DeferredResult final {
    using Object = std::remove_reference_t<Result>;
    static constexpr auto borrowed = std::is_reference_v<Result>;

    struct OwnedStorage final {
        alignas(Object) std::byte bytes[sizeof(Object)];
    };

    struct BorrowedStorage final {};

    using Storage = std::conditional_t<borrowed, BorrowedStorage, OwnedStorage>;

public:
    using FactoryResult = detail::FactoryResult<Result>;

    constexpr DeferredResult() noexcept = default;

    constexpr ~DeferredResult() noexcept {
        if constexpr (!borrowed) {
            if (value != nullptr) {
                std::destroy_at(value);
            }
        }
    }

    DeferredResult(const DeferredResult&) = delete;
    DeferredResult(DeferredResult&&) = delete;
    auto operator=(const DeferredResult&) -> DeferredResult& = delete;
    auto operator=(DeferredResult&&) -> DeferredResult& = delete;

    template<typename Factory>
    constexpr auto initialize(Factory&& factory) noexcept -> void {
        assert(value == nullptr);
        if constexpr (borrowed) {
            static_assert(std::is_same_v<std::invoke_result_t<Factory&&>, FactoryResult>);
            auto&& reference = std::forward<Factory>(factory)();
            value = std::addressof(reference);
        } else {
            value = detail::construct_from<Result>(storage.bytes, std::forward<Factory>(factory));
        }
    }

    constexpr auto operator*() noexcept -> Object& { return *value; }

    constexpr auto operator*() const noexcept -> decltype(auto) {
        if constexpr (borrowed) {
            return *value;
        } else {
            return static_cast<const Object&>(*value);
        }
    }

private:
    [[no_unique_address]] Storage storage;
    Object* value = nullptr;
};

} // namespace carven::runtime
