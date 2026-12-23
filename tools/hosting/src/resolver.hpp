#pragma once

#include "shape.hpp"

#include <carven/hosting/api.hpp>
#include <carven/runtime/text/string.hpp>
#include <carven/runtime/text/utf8.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace carven::hosting::detail {

struct Resolver {
    HostSourceResolver callback;
    std::optional<HostError> failure;
};

inline constexpr auto source_byte_limit = std::numeric_limits<std::uint32_t>::max();
inline constexpr auto source_limit_message = "source exceeds the 4294967295-byte input limit";

inline auto valid_source(const HostSource& source) noexcept -> bool {
    using carven::runtime::utf8_is_valid;
    return utf8_is_valid(source.module_path)
        && utf8_is_valid(source.origin)
        && utf8_is_valid(source.text);
}

template<class Module>
auto source_value(const HostSource& source) noexcept -> Module {
    using carven::runtime::String;
    auto value = Module {};
    field<"module">(value) = String::from_str(source.module_path);
    field<"origin">(value) = String::from_str(source.origin);
    field<"text">(value) = String::from_str(source.text);
    return value;
}

struct Resolution {
    std::optional<HostSource> source;

    template<class Result>
    operator Result() && noexcept {
        auto result = Result {};
        auto& [present, module] = result;
        if (source) {
            present = true;
            module = source_value<std::remove_cvref_t<decltype(module)>>(*source);
        }
        return result;
    }
};

inline auto resolve(std::size_t handle, const carven::runtime::String& requested) noexcept
    -> Resolution {
    auto& resolver = *reinterpret_cast<Resolver*>(handle);
    if (resolver.callback.resolve == nullptr) {
        return {};
    }

    auto received = resolver.callback.resolve(resolver.callback.context, requested.as_str());
    if (!received) {
        resolver.failure = std::move(received.error());
        return {};
    }
    if (!*received) {
        return {};
    }
    if ((*received)->text.size() > source_byte_limit) {
        resolver.failure = hosting_error(HostErrorKind::Input, source_limit_message);
        return {};
    }
    if (!valid_source(**received)) {
        resolver.failure = hosting_error(HostErrorKind::Input, "resolver returned invalid UTF-8");
        return {};
    }
    return {std::move(*received)};
}

} // namespace carven::hosting::detail
