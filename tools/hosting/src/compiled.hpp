#pragma once

#include <carven/hosting/api.hpp>

#include "context.hpp"

namespace carven::hosting::detail {

struct CompiledServices final {
    CompiledServices(std::span<const HostServiceBinding> services, bool allow_effects) noexcept;

    std::vector<HostServiceBinding> providers;
    std::vector<carven::runtime::hosting::detail::Binding> native;
};

auto prepare_compiled_call(
    const HostEntry& entry,
    std::span<const HostValue> arguments,
    HostLimits limits,
    std::shared_ptr<const CompiledServices> services
) noexcept -> std::expected<std::unique_ptr<HostCall>, HostError>;

} // namespace carven::hosting::detail
