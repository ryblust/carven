#include "kernel.hpp"

#if defined(PRODUCTS_STRINGZILLA)
#include <stringzilla/find.h>
#endif

namespace text_workload {

auto search(std::string_view text) -> std::uint64_t {
#if defined(PRODUCTS_STRINGZILLA)
    const auto* found = sz_find(text.data(), text.size(), search_pattern.data(), search_pattern.size());
    return found ? static_cast<std::uint64_t>(found - text.data()) + 1 : 0;
#else
    const auto offset = text.find(search_pattern);
    return offset == std::string_view::npos ? 0 : offset + 1;
#endif
}

auto short_text(std::string_view text) -> std::string {
    std::string result = "<";
    result += text;
    result += '>';
    return result;
}

auto short_pair(std::string_view left, std::string_view right) -> std::string {
    std::string result = "<";
    result += left;
    result += ':';
    result += right;
    result += '>';
    return result;
}

auto qualified(std::string_view scope, const std::string& name) -> std::string {
    std::string result = "::";
    result += scope;
    result += "::";
    result += name;
    return result;
}

auto descriptor(std::string_view access, std::string_view spelling) -> std::string {
    std::string result = "::carven::runtime::hosting::ParameterAccess::";
    result += access;
    result += "), ::std::type_identity<";
    result += spelling;
    result += ">{}}";
    return result;
}

} // namespace text_workload
