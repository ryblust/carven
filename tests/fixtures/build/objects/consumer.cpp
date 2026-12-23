#include "native.hpp"
#include <carven/api/library.hpp>
#include <cstdio>
int main() {
    if (carven::api::library::identity(42) != 42 || probe::keep_b() != 2) return 2;
    if (probe::order() != 123 || probe::branch() != 3) return 3;
    if (probe::alias_value() != 9 || probe::asm_value() != 65) return 4;
    std::puts("ABI: 123 / 3 / A");
}
