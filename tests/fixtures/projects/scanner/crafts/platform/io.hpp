#pragma once

#include <carven/runtime/text/string.hpp>
#include <carven/runtime/value/tuple.hpp>

#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>
#include <utility>

namespace scanner_io {

inline auto read(std::string_view path)
    -> carven::runtime::Tuple<carven::runtime::String, std::int32_t> {
    auto input = std::ifstream(std::string(path), std::ios::binary);
    if (!input) {
        return {{}, {1, {}}};
    }

    auto bytes = std::string(std::istreambuf_iterator<char>(input), {});
    if (input.bad()) {
        return {{}, {2, {}}};
    }
    if (!carven::runtime::utf8_is_valid(bytes)) {
        return {{}, {3, {}}};
    }

    return {carven::runtime::String::from_utf8(std::move(bytes)), {0, {}}};
}

} // namespace scanner_io
