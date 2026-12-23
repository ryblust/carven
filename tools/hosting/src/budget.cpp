#include <carven/hosting/value.hpp>

auto host_check_text(std::string_view text, HostLimits limits) noexcept
    -> std::expected<void, HostError> {
    return host_native_text_check(text, limits);
}

auto host_native_elements(std::size_t count, HostLimits& budget) noexcept
    -> std::expected<void, HostError> {
    if (count > budget.value_elements) {
        return std::unexpected(
            hosting_error(HostErrorKind::Arguments, "host value exceeds its aggregate limit")
        );
    }
    const auto error =
        carven::runtime::hosting::detail::native_elements_error(count, budget.aggregate_work);
    if (!error.empty()) {
        return std::unexpected(hosting_error(HostErrorKind::Arguments, std::string(error)));
    }
    return {};
}

auto host_native_text_check(std::string_view text, HostLimits& budget) noexcept
    -> std::expected<void, HostError> {
    const auto error = carven::runtime::hosting::detail::native_text_error(
        text,
        budget.byte_work,
        budget.value_bytes,
        hosting_valid_text
    );
    if (!error.empty()) {
        return std::unexpected(hosting_error(HostErrorKind::Arguments, std::string(error)));
    }
    return {};
}

auto host_native_bytes_check(std::size_t size, HostLimits& budget) noexcept
    -> std::expected<void, HostError> {
    const auto error = carven::runtime::hosting::detail::native_bytes_error(
        size,
        budget.byte_work,
        budget.value_bytes
    );
    if (!error.empty()) {
        return std::unexpected(hosting_error(HostErrorKind::Arguments, std::string(error)));
    }
    return {};
}
