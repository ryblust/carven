#pragma once

#include <cstdio>

inline auto print_generated_path(const char* file = __builtin_FILE()) noexcept -> void {
    std::printf("generated=%s\n", file);
}

auto print_handwritten_path() noexcept -> void;
