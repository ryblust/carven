#pragma once

#include <cassert>
#include <cstddef>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>

namespace carven::hosting::detail {

struct Slot {
    std::shared_ptr<const void> value;
    const void* type = nullptr;
};

template<class T>
inline constexpr unsigned char slot_type = 0;

template<class T>
void publish(std::size_t handle, T&& value) noexcept {
    using Value = std::remove_cvref_t<T>;
    auto& slot = *reinterpret_cast<Slot*>(handle);
    slot.value = std::make_shared<const Value>(std::forward<T>(value));
    slot.type = &slot_type<Value>;
}

struct Borrow {
    const Slot& slot;

    template<class T>
    operator const T*() const noexcept {
        if (slot.type != &slot_type<T>) return nullptr;
        return static_cast<const T*>(slot.value.get());
    }
};

inline auto borrow(std::size_t handle) noexcept -> Borrow {
    return {*reinterpret_cast<const Slot*>(handle)};
}

// The invocation owns this cell. Poll temporarily takes its Source value
// and restores it before handing control back to the host.
struct CallSlot {
    std::shared_ptr<void> value;
    const void* type = nullptr;
    bool (*present)(const void*) noexcept = nullptr;
};

template<class T>
void publish_call(std::size_t handle, T&& value) noexcept {
    using Value = std::remove_cvref_t<T>;
    using Cell = std::optional<Value>;
    auto& slot = *reinterpret_cast<CallSlot*>(handle);
    if (!slot.value) {
        slot.value = std::make_shared<Cell>();
        slot.type = &slot_type<Value>;
        slot.present = [](const void* cell) noexcept {
            return static_cast<const Cell*>(cell)->has_value();
        };
    }
    assert(slot.type == &slot_type<Value>);
    auto& cell = *static_cast<Cell*>(slot.value.get());
    assert(!cell);
    cell.emplace(std::forward<T>(value));
}

inline auto has_call(std::size_t handle) noexcept -> bool {
    const auto& slot = *reinterpret_cast<const CallSlot*>(handle);
    return slot.value && slot.present(slot.value.get());
}

struct CallTake {
    CallSlot& slot;

    template<class T>
    operator T() && noexcept {
        assert(slot.type == &slot_type<T>);
        auto& cell = *static_cast<std::optional<T>*>(slot.value.get());
        assert(cell);
        auto value = std::move(*cell);
        cell.reset();
        return value;
    }
};

inline auto take_call(std::size_t handle) noexcept -> CallTake {
    return {*reinterpret_cast<CallSlot*>(handle)};
}

} // namespace carven::hosting::detail

#include <string_view>

namespace carven::hosting::detail {

struct Sink {
    void* context;
    void (*write)(void*, bool, std::string_view) noexcept;
};

template<class Text>
void output(std::size_t handle, bool error, const Text& text) noexcept {
    const auto& sink = *reinterpret_cast<const Sink*>(handle);
    if (sink.write != nullptr) sink.write(sink.context, error, text.as_str());
}

} // namespace carven::hosting::detail
