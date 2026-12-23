#pragma once

#include <carven/runtime/execution/execution.hpp>

#include "../../../src/evaluation/native/completion.hpp"

namespace carven::testing::fixtures::pending {

inline std::size_t completed = 0;

inline auto completions() noexcept -> std::size_t {
    return completed;
}

class External final : public carven::evaluation::native::Pending::Action {
    bool cancelled = false;

public:
    auto advance() noexcept -> carven::evaluation::native::Pending::Progress override {
        return cancelled ? carven::evaluation::native::Pending::Progress::Complete
                         : carven::evaluation::native::Pending::Progress::Waiting;
    }

    auto wait(std::optional<std::int64_t>) noexcept -> bool override { return false; }

    auto cancel() noexcept -> void override { cancelled = true; }

    auto take_completion(std::size_t) noexcept -> carven::evaluation::native::Completion override {
        if (cancelled) {
            ++completed;
        }
        return carven::evaluation::native::Completion::stopped();
    }
};

inline auto external() noexcept -> carven::evaluation::native::Pending {
    return carven::evaluation::native::Pending(std::make_shared<External>());
}

} // namespace carven::testing::fixtures::pending
