#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace text_workload {

inline constexpr std::string_view search_pattern = "runtime::trace::<String>";
auto search(std::string_view text) -> std::uint64_t;
auto short_text(std::string_view text) -> std::string;
auto short_pair(std::string_view left, std::string_view right) -> std::string;
auto qualified(std::string_view scope, const std::string& name) -> std::string;
auto descriptor(std::string_view access, std::string_view spelling) -> std::string;

} // namespace text_workload
