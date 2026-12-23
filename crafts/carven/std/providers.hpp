#pragma once

#include <carven/std/providers/bindings.hpp>

namespace carven::standard {

template<typename Operation, typename Conversion>
auto visit_native_bindings(Operation operation, Conversion conversion, bool query) noexcept
    -> void {
    detail::visit_bindings(operation, conversion, query, operation);
}

} // namespace carven::standard
