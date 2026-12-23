#include "probe.hpp"
#include <carven/api/bridge_api.hpp>

#include <cstdio>
#include <filesystem>

int main(int count, char** inputs) {
    if (count != 3 || !std::filesystem::is_regular_file(inputs[1])
        || !std::filesystem::is_regular_file(inputs[2])) return 1;
    if (carven::api::bridge_api::marker() != 47) return 3;
    if (!native_probe::physical_location() || native_probe::initializations() != 12) return 2;
    std::printf("explicit-bridge %d\n", native_probe::value());
}
