#include <carven/providers/tests/fixtures/codegen/interop/bridge.hpp>

namespace {

int released = 0;

struct Resource {
    ~Resource() { ++released; }
};

struct ReadFailure {};

} // namespace

auto releases() noexcept -> int { return released; }

namespace carven::providers::tests::fixtures::codegen::interop::bridge::read {

auto invoke(Argument<0> mode) noexcept -> Completion {
    try {
        const Resource guard;
        if (mode == 1) throw ReadFailure{};
        if (mode == 2) return Completion::stopped();
        return Completion::success(17);
    } catch (const ReadFailure&) {
        return Completion::failure(input::Error{42});
    }
}

} // namespace carven::providers::tests::fixtures::codegen::interop::bridge::read
