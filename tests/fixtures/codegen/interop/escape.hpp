#pragma once

#include <cstdint>
#include <cstdlib>
#include <exception>

namespace interop {

inline auto escape() -> std::int32_t {
    std::set_terminate([] { std::_Exit(73); });
    throw 42;
}

} // namespace interop
