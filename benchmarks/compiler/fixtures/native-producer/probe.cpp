#include "probe.hpp"
#include <probe-value.hpp>
#include <source_location>
#include <string_view>

#if __has_include(<native-producer-shadow.hpp>)
#include <native-producer-shadow.hpp>
#else
#define NATIVE_PROBE_EFFECTIVE NATIVE_PROBE_VALUE
#endif

namespace {
volatile int initialized = 0;
struct Initializer {
    explicit Initializer(int n) noexcept { initialized = 10 * initialized + n; }
};
Initializer alpha(1);
Initializer beta(2);
}

int native_probe::value() noexcept { return NATIVE_PROBE_EFFECTIVE; }
int native_probe::initializations() noexcept { return initialized; }
bool native_probe::physical_location() noexcept {
    const auto current = std::string_view(std::source_location::current().file_name());
    return current == __FILE__ && current.starts_with('/') && current.ends_with("/probe.cpp")
        && current.find("carven-generated") == std::string_view::npos;
}
const char* native_probe::source_file() noexcept { return __FILE__; }
