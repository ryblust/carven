#include <carven/api/bridge.hpp>
#include <cstdio>

int main() {
    const auto result = carven::api::bridge::calculate();
    if (const auto* success = result.success_if()) {
        std::printf("%d\n", success->value);
        return 0;
    }
    return 1;
}
