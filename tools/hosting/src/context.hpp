#pragma once

#include <carven/hosting/api.hpp>

// The invocation owns the registrations. This view and the context are destroyed
// after its pending calls release their borrows.
struct HostEnvironment final {
    HostLimits limits;
    std::span<const HostServiceBinding> providers;
    std::span<const carven::runtime::hosting::detail::Binding> native {};
    carven::runtime::execution::Driver* native_driver = nullptr;
};
