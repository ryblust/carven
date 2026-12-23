#include "json.hpp"

#include <glaze/json.hpp>
#include <glaze/json/generic.hpp>
#include <glaze/version.hpp>

static_assert(glz::version == glz::version_t{9, 1, 0});

namespace products {

namespace {

struct StrictOptions : glz::opts {
    bool validate_skipped = true;
    bool validate_trailing_whitespace = true;
    bool validate_utf8 = true;
};

constexpr auto strict = [] {
    auto options = StrictOptions{};
    options.null_terminated = false;
    return options;
}();

template<bool visit_members>
auto read_records(std::string_view text) -> std::uint64_t {
    auto tree = glz::generic{};
    if (glz::read<strict>(tree, text) || !tree.is_object()) {
        return 0;
    }
    const auto& root = tree.get_object();
    const auto records = root.find("records");
    if (records == root.end() || !records->second.is_array()) {
        return 0;
    }
    std::uint64_t fields = 0;
    for (const auto& record : records->second.get_array()) {
        if (!record.is_object()) {
            return 0;
        }
        if constexpr (visit_members) {
            for (const auto& [name, value] : record.get_object()) {
                fields += name.size();
                if (value.is_string()) {
                    fields += value.get_string().size();
                } else if (value.is_number()) {
                    ++fields;
                } else {
                    return 0;
                }
            }
        } else {
            fields += record.get_object().size();
        }
    }
    return fields;
}

} // namespace

auto validate(std::string_view text) -> std::uint64_t {
    auto value = glz::skip{};
    return !glz::read<strict>(value, text);
}

auto record_fields(std::string_view text) -> std::uint64_t {
    return read_records<false>(text);
}

auto record_text_bytes(std::string_view text) -> std::uint64_t {
    return read_records<true>(text);
}

} // namespace products
