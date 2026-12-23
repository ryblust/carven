#pragma once

#include <cstddef>
#include <cstdint>

namespace carven::runtime {

class String;

}

namespace carven::driver::timing {

auto begin(bool stages) noexcept -> void;
auto seal() noexcept -> void;
auto finish() noexcept -> std::uint64_t;
auto phase_count() noexcept -> std::size_t;
auto phase_label(std::size_t index) noexcept -> carven::runtime::String;
auto phase_parent(std::size_t index) noexcept -> std::size_t;
auto phase_nanoseconds(std::size_t index) noexcept -> std::uint64_t;
auto clear() noexcept -> void;

} // namespace carven::driver::timing
