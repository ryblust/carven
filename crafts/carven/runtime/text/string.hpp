#pragma once

#include <carven/runtime/text/utf8.hpp>
#include <carven/runtime/text/value.hpp>

namespace carven::runtime {

constexpr auto String::from_utf8(std::string bytes, SourceSite site) noexcept -> String {
    checked_utf8(bytes, site);
    return String(std::move(bytes));
}

} // namespace carven::runtime
