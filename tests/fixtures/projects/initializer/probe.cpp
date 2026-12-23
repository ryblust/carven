#include "probe.hpp"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <new>

namespace {

auto watched = std::uintptr_t();
auto was_released = false;

void release(void* pointer) noexcept {
    if (pointer != nullptr && reinterpret_cast<std::uintptr_t>(pointer) == watched) {
        was_released = true;
    }
    std::free(pointer);
}

} // namespace

auto operator new(std::size_t count) -> void* {
    if (auto* pointer = std::malloc(count == 0 ? 1 : count)) {
        return pointer;
    }
    throw std::bad_alloc();
}

auto operator new[](std::size_t count) -> void* {
    return ::operator new(count);
}

void operator delete(void* pointer) noexcept {
    release(pointer);
}

void operator delete[](void* pointer) noexcept {
    release(pointer);
}

void operator delete(void* pointer, std::size_t) noexcept {
    release(pointer);
}

void operator delete[](void* pointer, std::size_t) noexcept {
    release(pointer);
}

namespace initializer_probe {

auto observe(std::string_view text) noexcept -> int {
    watched = reinterpret_cast<std::uintptr_t>(text.data());
    was_released = false;
    return text.size() == 310 ? 7 : 0;
}

auto released(int scalar) noexcept -> bool {
    return scalar == 7 && watched != 0 && was_released;
}

} // namespace initializer_probe
