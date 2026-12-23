#pragma once
namespace probe {
    void mark(int value) noexcept;
    int order() noexcept;
    int alias_value() noexcept;
    int asm_value() noexcept;
    int branch() noexcept;
    int keep_b() noexcept;
}
