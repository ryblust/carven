#pragma once

#include <carven/runtime/text/string.hpp>
#include <istream>
#include <string>
#include <utility>

namespace collector {

inline auto next_record(std::istream& input) -> carven::runtime::String {
    std::string line;
    while (std::getline(input, line)) {
        if (!line.empty()) {
            return carven::runtime::String::from_utf8(std::move(line));
        }
    }
    return {};
}

} // namespace collector
