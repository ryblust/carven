#pragma once

#include <cstddef>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

namespace carven::hosting::detail {

template<std::size_t Size>
struct SourceName {
    char text[Size];

    constexpr SourceName(const char (&name)[Size]) noexcept {
        for (auto index = std::size_t(0); index < Size; ++index) {
            text[index] = name[index];
        }
    }
};

template<SourceName Name, class... Entries>
consteval auto named_index(const std::tuple<Entries...>& entries) noexcept -> std::size_t {
    auto position = std::size_t(0);
    auto found = sizeof...(Entries);
    const auto select = [&](const auto& entry) {
        if (entry.first == std::string_view(Name.text, sizeof(Name.text) - 1)) {
            found = position;
        }
        ++position;
    };
    std::apply([&](const auto&... entry) { (select(entry), ...); }, entries);
    return found;
}

template<SourceName Name, class Record>
constexpr decltype(auto) field(Record&& record) noexcept {
    using Type = std::remove_cvref_t<Record>;
    constexpr auto fields = carven_fields(static_cast<Type*>(nullptr));
    constexpr auto index = named_index<Name>(fields);
    if constexpr (index < std::tuple_size_v<decltype(fields)>) {
        return std::forward<Record>(record).*std::get<index>(fields).second;
    } else {
        static_assert(index < std::tuple_size_v<decltype(fields)>, "generated field is missing");
    }
}

template<SourceName Name, class Enum>
constexpr auto enum_case() noexcept {
    constexpr auto cases = carven_cases(static_cast<Enum*>(nullptr));
    constexpr auto index = named_index<Name>(cases);
    if constexpr (index < std::tuple_size_v<decltype(cases)>) {
        return std::get<index>(cases);
    } else {
        static_assert(index < std::tuple_size_v<decltype(cases)>, "generated enum case is missing");
    }
}

} // namespace carven::hosting::detail
