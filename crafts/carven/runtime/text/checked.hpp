#pragma once

#include <carven/runtime/text/scalar.hpp>
#include <carven/runtime/value/outcome.hpp>

namespace carven::runtime {

// The checked standard record carries exactly one u32, the original argument.
template<typename Failure>
auto check_scalar(Failure input) noexcept -> Outcome<char32_t, Failure> {
    using Result = Outcome<char32_t, Failure>;
    const auto& [value] = input;
    const auto scalar = static_cast<char32_t>(value);
    if (!valid_scalar(scalar)) {
        return Result::failure(input);
    }
    return Result::success(scalar);
}

} // namespace carven::runtime
