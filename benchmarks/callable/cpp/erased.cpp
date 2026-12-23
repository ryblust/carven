#include "erased.hpp"

auto erased(Callback callback, Word count, Word seed) noexcept -> Result {
    auto state = seed;
    for (Word index = 0; index < count; ++index) {
        auto result = callback(state);
        if (result.is_stopped()) {
            return Result::stopped();
        }
        state = result.success_if()->value;
    }
    return Result::success(state);
}
