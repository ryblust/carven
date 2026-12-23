#pragma once

#include "shape.hpp"

#include <carven/api/tools/hosting/src/entry.hpp>
#include <carven/hosting/api.hpp>

#include <expected>
#include <optional>

namespace carven::hosting::detail {

using carven::api::evaluation::value::tape::Atom;
using Atoms = carven::runtime::Vector<Atom>;

auto append_argument(const HostValue& value, HostLimits& limits, Atoms& atoms) noexcept
    -> std::expected<void, HostError>;

auto value_result(Atoms&& atoms) noexcept -> std::optional<HostValue>;

} // namespace carven::hosting::detail
