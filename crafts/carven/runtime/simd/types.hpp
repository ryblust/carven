#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

// Declarations and implementation must select the same inline ABI namespace.
#if !defined(CARVEN_SIMD_FORCE_PORTABLE) && defined(__aarch64__) && defined(__ARM_NEON)
#define CARVEN_SIMD_BACKEND_HEADER <carven/runtime/simd/neon.hpp>
#define CARVEN_SIMD_ABI neon
#define CARVEN_SIMD_NATIVE_BACKEND true
#elif !defined(CARVEN_SIMD_FORCE_PORTABLE) && defined(__AVX2__)
#define CARVEN_SIMD_BACKEND_HEADER <carven/runtime/simd/avx2.hpp>
#define CARVEN_SIMD_ABI avx2
#define CARVEN_SIMD_NATIVE_BACKEND true
#else
#define CARVEN_SIMD_BACKEND_HEADER <carven/runtime/simd/portable.hpp>
#define CARVEN_SIMD_ABI portable
#define CARVEN_SIMD_NATIVE_BACKEND false
#endif

namespace carven::runtime::simd::inline CARVEN_SIMD_ABI {

inline constexpr auto uses_native_backend = CARVEN_SIMD_NATIVE_BACKEND;

template<typename Element, std::size_t Lanes>
struct Vector;

template<typename Element, std::size_t Lanes>
struct Mask;

template<typename Element, std::size_t Lanes>
auto carven_inline_value(Vector<Element, Lanes>*) noexcept -> std::true_type;

template<typename Element, std::size_t Lanes>
auto carven_inline_value(Mask<Element, Lanes>*) noexcept -> std::true_type;

using U8x16 = Vector<std::uint8_t, 16>;
using U8x32 = Vector<std::uint8_t, 32>;
using F32x4 = Vector<float, 4>;
using F32x8 = Vector<float, 8>;
using Mask16 = Mask<std::uint8_t, 16>;
using Mask32 = Mask<std::uint8_t, 32>;
using Mask4 = Mask<float, 4>;
using Mask8 = Mask<float, 8>;

} // namespace carven::runtime::simd::CARVEN_SIMD_ABI

#undef CARVEN_SIMD_NATIVE_BACKEND
