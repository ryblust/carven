#pragma once

#include <carven/std/fs/native.hpp>

#include <memory>
#include <optional>

namespace carven::driver::query {

struct Observation final {
    standard::fs::QueryObservations inputs;
    std::optional<standard::fs::QueryObservationScope> scope;

    Observation() noexcept : scope(std::in_place, inputs) {}
};

using Capture = std::shared_ptr<Observation>;
using Paths = runtime::Slice<runtime::String>;

struct Inputs {
    Capture owner;
    Paths files, directories, missing, paths;
    bool complete;
};

inline auto observe(bool enabled) noexcept -> Capture {
    return enabled ? std::make_shared<Observation>() : Capture {};
}

inline auto collect(const Capture& capture) noexcept -> Inputs {
    capture->scope.reset();
    const auto& inputs = capture->inputs;
    return {
        .owner = capture,
        .files = Paths(inputs.files),
        .directories = Paths(inputs.directories),
        .missing = Paths(inputs.missing),
        .paths = Paths(inputs.paths),
        .complete = inputs.complete
    };
}

} // namespace carven::driver::query
