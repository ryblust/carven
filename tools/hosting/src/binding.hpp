#pragma once

#include "../../../src/evaluation/native/execution.hpp"

#include <carven/hosting/api.hpp>

namespace carven::hosting::detail {

using carven::evaluation::native::Catalog;

auto make_catalog(HostSessionOptions options) noexcept -> std::expected<Catalog, HostError>;

} // namespace carven::hosting::detail
