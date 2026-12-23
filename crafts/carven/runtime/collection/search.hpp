#pragma once

#include <carven/runtime/collection/slice.hpp>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>
#include <type_traits>

namespace carven::runtime {

// Aggregate initialization evaluates the receiver before the query. The
// references live only through the immediate call, including for temporaries.
template<typename Element, typename Query>
struct SequenceSearch final {
    Slice<Element> items;
    const Query& value;

    constexpr auto find() const noexcept -> std::optional<std::size_t> {
        if constexpr (
            std::is_same_v<Element, std::uint8_t> && std::is_same_v<Query, std::uint8_t>
        ) {
            if (!std::is_constant_evaluated() && items.size() >= 32) {
                const auto* hit = static_cast<const Element*>(
                    std::memchr(items.data(), value, items.size())
                );
                if (hit == nullptr) {
                    return std::nullopt;
                }
                return static_cast<std::size_t>(hit - items.data());
            }
        }
        for (std::size_t i = 0; i != items.size(); ++i) {
            if (items.data()[i] == value) {
                return i;
            }
        }
        return std::nullopt;
    }
};

} // namespace carven::runtime
