#pragma once

#include "../../../src/evaluation/native/value.hpp"

#include <carven/hosting/api.hpp>

#include <expected>

namespace carven::hosting::detail {

auto provider_value(const HostValue& value, HostLimits& limits) noexcept
    -> std::expected<carven::evaluation::native::Object, HostError>;

} // namespace carven::hosting::detail
