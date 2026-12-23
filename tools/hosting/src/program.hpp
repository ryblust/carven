#pragma once

#include <carven/hosting/api.hpp>

#include "binding.hpp"
#include "slot.hpp"

struct HostProgramState {
    carven::hosting::detail::Slot program;
    std::string module;
};

struct HostFunctionState {
    std::shared_ptr<const HostProgramState> owner;
    std::size_t index;
    std::size_t arity;
    bool asynchronous;
};

namespace carven::hosting::detail {

auto supported(HostCallOptions options) noexcept -> bool;

auto load_program(
    std::string_view module,
    std::span<const HostSource> inputs,
    HostOutput output,
    HostSourceResolver dependencies,
    const Catalog& catalog
) noexcept -> std::expected<std::shared_ptr<const HostProgramState>, HostError>;

auto validate_providers(const HostProgramState& program, const Catalog& catalog) noexcept
    -> std::expected<void, HostError>;

auto validate_module(std::string_view module) noexcept -> std::expected<void, HostError>;

auto replacement_signature(const HostFunctionState& function) noexcept
    -> std::expected<std::string, HostError>;

auto prepare_call(
    std::shared_ptr<const HostFunctionState> function,
    std::span<const HostValue> arguments,
    HostCallOptions options,
    const Catalog& catalog = {}
) noexcept -> std::expected<std::unique_ptr<HostCall>, HostError>;

} // namespace carven::hosting::detail
