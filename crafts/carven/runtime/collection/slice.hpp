#pragma once

#include <carven/runtime/collection/index.hpp>

#include <array>
#include <cstddef>
#include <span>
#include <type_traits>
#include <utility>

namespace carven::runtime {

// The provider retains live, unchanged backing storage for every use of the view.
template<typename Element>
class Slice final {
public:
    constexpr Slice() noexcept = default;

    // Accept exact element pointers only. A derived array has a different stride.
    template<typename Value>
        requires std::is_same_v<const Value, const Element>
    constexpr Slice(const Value* first, std::size_t size) noexcept
        : storage(first),
          length(size) {}

    // Exclude this view before testing a range conversion: copying a view does
    // not iterate its elements and remains valid while Element is incomplete.
    template<typename Range>
        requires (
            !std::is_same_v<std::remove_cvref_t<Range>, Slice>
            && std::is_convertible_v<Range&&, std::span<const Element>>
        )
    constexpr explicit Slice(Range&& input) noexcept {
        const std::span<const Element> view(std::forward<Range>(input));
        storage = view.data();
        length = view.size();
    }

    constexpr auto data() const noexcept -> const Element* { return storage; }

    constexpr auto size() const noexcept -> std::size_t { return length; }

    constexpr auto empty() const noexcept -> bool { return length == 0; }

    constexpr auto begin() const noexcept -> const Element* { return storage; }

    constexpr auto end() const noexcept -> const Element* {
        return empty() ? storage : storage + length;
    }

    // A native subscript reports this position; generated code calls
    // checked_slice_index with the position of the Carven subscript.
    template<Integer Index>
    constexpr auto operator[](Index index) const noexcept -> const Element& {
        return storage[checked_index_offset(index, size(), SourceSite::native())];
    }

    constexpr auto slice(std::size_t start, std::size_t end, SourceSite site) const noexcept
        -> Slice {
        if (start > end || end > size()) {
            trap("slice range is out of bounds", site);
        }
        return Slice(start == 0 ? storage : storage + start, end - start);
    }

private:
    // A view needs no element layout. Instantiate span only for native range conversion.
    const Element* storage = nullptr;
    std::size_t length = 0;
};

template<typename Element, SequenceIndex Index>
constexpr auto checked_slice_index(Slice<Element> slice, Index index, SourceSite site) noexcept
    -> const Element& {
    return slice.data()[checked_index_offset(index, slice.size(), site)];
}

template<typename Element>
constexpr auto slice(Slice<Element> input) noexcept -> Slice<Element> {
    return input;
}

template<typename Element, std::size_t Size>
constexpr auto slice(const std::array<Element, Size>& input) noexcept -> Slice<Element> {
    if constexpr (Size == 0) {
        return {};
    } else {
        return Slice<Element>(input.data(), Size);
    }
}

} // namespace carven::runtime
