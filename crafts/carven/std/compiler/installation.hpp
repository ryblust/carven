#pragma once

namespace carven::standard::toolchain::detail {

// The compiler driver sets its role before it evaluates any Carven source.
inline constinit bool compiler_entry = false;

inline auto enter_compiler() noexcept -> void {
    compiler_entry = true;
}

inline auto is_compiler() noexcept -> bool {
    return compiler_entry;
}

} // namespace carven::standard::toolchain::detail
