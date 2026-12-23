#pragma once

#include <carven/runtime/collection/vector.hpp>
#include <carven/runtime/execution/operation.hpp>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace carven::standard::io {

auto write_stdout(std::string_view bytes) noexcept -> std::int32_t;
auto terminal_columns(bool error) noexcept -> std::size_t;
auto stderr_supports_ansi() noexcept -> bool;
auto stderr_is_terminal() noexcept -> bool;

auto write_output(runtime::Vector<std::uint8_t> bytes) noexcept
    -> runtime::execution::AsyncOperation<std::int32_t>;

} // namespace carven::standard::io
