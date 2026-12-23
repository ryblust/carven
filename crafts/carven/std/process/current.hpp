#pragma once

#include <carven/runtime/collection/vector.hpp>
#include <carven/runtime/text/string.hpp>

#include <cstdint>
#include <string_view>
#include <tuple>
#include <utility>

namespace carven::standard::process {

struct TextResult final {
    std::int32_t code;
    runtime::String text;
    auto take_text() noexcept -> runtime::String;

    friend constexpr auto carven_fields(TextResult*) noexcept {
        return std::tuple {
            std::pair {"code", &TextResult::code},
            std::pair {"text", &TextResult::text}
        };
    }
};

struct ArgumentsResult final {
    std::int32_t code;
    runtime::Vector<runtime::String> arguments;
    auto take_arguments() noexcept -> runtime::Vector<runtime::String>;

    friend constexpr auto carven_fields(ArgumentsResult*) noexcept {
        return std::tuple {
            std::pair {"code", &ArgumentsResult::code},
            std::pair {"arguments", &ArgumentsResult::arguments}
        };
    }
};

// Queries the current host process. Arguments exclude the executable name.
auto arguments() noexcept -> ArgumentsResult;

auto executable() noexcept -> TextResult;

// Names the loaded main executable image. Unsupported images return empty.
auto image_identity() noexcept -> runtime::String;

// Resolves PATH without canonicalizing the selected executable's name.
auto find_executable(std::string_view name) noexcept -> TextResult;

// 0: Windows, 1: macOS, 2: Linux, 3: another operating system.
auto operating_system() noexcept -> std::int32_t;

auto environment(std::string_view name) noexcept -> TextResult;

auto environment_set(std::string_view name) noexcept -> bool;

auto process_id() noexcept -> std::uint32_t;

auto parent_process_id() noexcept -> std::uint32_t;

auto parallelism() noexcept -> std::int32_t;

} // namespace carven::standard::process
