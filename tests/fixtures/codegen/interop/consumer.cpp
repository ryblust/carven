#include <carven/api/tests/fixtures/codegen/interop/bridge.hpp>

namespace api = carven::api::tests::fixtures::codegen::interop;

auto releases() noexcept -> int;

int main(int argc, char**) {
    if (argc > 1) {
        try {
            static_cast<void>(api::bridge::unhandled());
        } catch (...) {
            return 1;
        }
        return 2;
    }

    const auto ok = api::bridge::transfer(0);
    if (!ok.success_if() || ok.success_if()->value != 17 || releases() != 1) return 3;
    const auto recovered = api::bridge::recover();
    if (!recovered.success_if() || recovered.success_if()->value != 42 || releases() != 2) return 4;

    const auto read = api::bridge::transfer(1);
    const auto* input = read.failure_if<api::input::Error>();
    if (!input || input->code != 42 || read.failure_if<api::output::Error>()) return 5;
    if (releases() != 3) return 6;

    const auto write = api::bridge::transfer(-1);
    const auto* output = write.failure_if<api::output::Error>();
    if (!output || output->code != 42 || write.failure_if<api::input::Error>()) return 7;
    if (releases() != 3) return 8;

    const auto stopped = api::bridge::transfer(2);
    if (!stopped.is_stopped() || stopped.success_if() || releases() != 4) return 9;
    return 0;
}
