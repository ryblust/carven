#pragma once

// AArch64 NEON realization of the backend contract. Include simd.hpp instead.
#if !defined(CARVEN_SIMD_INLINE)
#error "include carven/runtime/simd/simd.hpp instead of a SIMD backend header"
#endif

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>

#include <arm_neon.h>

namespace carven::runtime::simd::inline neon::backend {

// Wide logical vectors use two 128-bit registers.
template<std::size_t Bytes>
struct Storage;

template<>
struct Storage<16> final {
    using Value = uint8x16_t;
};

template<>
struct Storage<32> final {
    struct Value final {
        uint8x16_t low;
        uint8x16_t high;
    };
};

template<std::size_t Bytes, typename Operation>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL
map(typename Storage<Bytes>::Value a, Operation operation) noexcept ->
    typename Storage<Bytes>::Value {
    if constexpr (Bytes == 16) {
        return operation(a);
    } else {
        return {.low = operation(a.low), .high = operation(a.high)};
    }
}

template<std::size_t Bytes, typename Operation>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL
map(typename Storage<Bytes>::Value a,
    typename Storage<Bytes>::Value b,
    Operation operation) noexcept -> typename Storage<Bytes>::Value {
    if constexpr (Bytes == 16) {
        return operation(a, b);
    } else {
        return {.low = operation(a.low, b.low), .high = operation(a.high, b.high)};
    }
}

template<std::size_t Bytes, typename Operation>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL map_floats(
    typename Storage<Bytes>::Value a,
    typename Storage<Bytes>::Value b,
    Operation operation
) noexcept -> typename Storage<Bytes>::Value {
    return map<Bytes>(a, b, [operation](uint8x16_t a, uint8x16_t b) noexcept {
        return vreinterpretq_u8_f32(operation(vreinterpretq_f32_u8(a), vreinterpretq_f32_u8(b)));
    });
}

template<std::size_t Bytes, typename Operation>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL compare_floats(
    typename Storage<Bytes>::Value a,
    typename Storage<Bytes>::Value b,
    Operation operation
) noexcept -> typename Storage<Bytes>::Value {
    return map<Bytes>(a, b, [operation](uint8x16_t a, uint8x16_t b) noexcept {
        return vreinterpretq_u8_u32(operation(vreinterpretq_f32_u8(a), vreinterpretq_f32_u8(b)));
    });
}

template<std::size_t Bytes>
using Value = typename Storage<Bytes>::Value;

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL splat_bytes(std::uint8_t element) noexcept
    -> Value<Bytes> {
    const auto chunk = vdupq_n_u8(element);
    if constexpr (Bytes == 16) {
        return chunk;
    } else {
        return {.low = chunk, .high = chunk};
    }
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL splat_floats(float element) noexcept -> Value<Bytes> {
    const auto chunk = vreinterpretq_u8_f32(vdupq_n_f32(element));
    if constexpr (Bytes == 16) {
        return chunk;
    } else {
        return {.low = chunk, .high = chunk};
    }
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL load(const void* data) noexcept -> Value<Bytes> {
    const auto* bytes = static_cast<const std::uint8_t*>(data);
    if constexpr (Bytes == 16) {
        return vld1q_u8(bytes);
    } else {
        return {.low = vld1q_u8(bytes), .high = vld1q_u8(bytes + 16)};
    }
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL store(void* data, Value<Bytes> value) noexcept -> void {
    auto* bytes = static_cast<std::uint8_t*>(data);
    if constexpr (Bytes == 16) {
        vst1q_u8(bytes, value);
    } else {
        vst1q_u8(bytes, value.low);
        vst1q_u8(bytes + 16, value.high);
    }
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL add_bytes(Value<Bytes> a, Value<Bytes> b) noexcept
    -> Value<Bytes> {
    return map<Bytes>(a, b, [](auto a, auto b) noexcept { return vaddq_u8(a, b); });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL sub_bytes(Value<Bytes> a, Value<Bytes> b) noexcept
    -> Value<Bytes> {
    return map<Bytes>(a, b, [](auto a, auto b) noexcept { return vsubq_u8(a, b); });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL bit_and(Value<Bytes> a, Value<Bytes> b) noexcept
    -> Value<Bytes> {
    return map<Bytes>(a, b, [](auto a, auto b) noexcept { return vandq_u8(a, b); });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL bit_or(Value<Bytes> a, Value<Bytes> b) noexcept
    -> Value<Bytes> {
    return map<Bytes>(a, b, [](auto a, auto b) noexcept { return vorrq_u8(a, b); });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL bit_xor(Value<Bytes> a, Value<Bytes> b) noexcept
    -> Value<Bytes> {
    return map<Bytes>(a, b, [](auto a, auto b) noexcept { return veorq_u8(a, b); });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL bit_not(Value<Bytes> a) noexcept -> Value<Bytes> {
    return map<Bytes>(a, [](auto a) noexcept { return vmvnq_u8(a); });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL equal_bytes(Value<Bytes> a, Value<Bytes> b) noexcept
    -> Value<Bytes> {
    return map<Bytes>(a, b, [](auto a, auto b) noexcept { return vceqq_u8(a, b); });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL less_bytes(Value<Bytes> a, Value<Bytes> b) noexcept
    -> Value<Bytes> {
    return map<Bytes>(a, b, [](auto a, auto b) noexcept { return vcltq_u8(a, b); });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL add_floats(Value<Bytes> a, Value<Bytes> b) noexcept
    -> Value<Bytes> {
    return map_floats<Bytes>(a, b, [](auto a, auto b) noexcept { return vaddq_f32(a, b); });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL sub_floats(Value<Bytes> a, Value<Bytes> b) noexcept
    -> Value<Bytes> {
    return map_floats<Bytes>(a, b, [](auto a, auto b) noexcept { return vsubq_f32(a, b); });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL mul_floats(Value<Bytes> a, Value<Bytes> b) noexcept
    -> Value<Bytes> {
    return map_floats<Bytes>(a, b, [](auto a, auto b) noexcept { return vmulq_f32(a, b); });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL div_floats(Value<Bytes> a, Value<Bytes> b) noexcept
    -> Value<Bytes> {
    return map_floats<Bytes>(a, b, [](auto a, auto b) noexcept { return vdivq_f32(a, b); });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL sqrt_floats(Value<Bytes> value) noexcept -> Value<Bytes> {
    return map<Bytes>(value, [](auto value) noexcept {
        return vreinterpretq_u8_f32(vsqrtq_f32(vreinterpretq_f32_u8(value)));
    });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL equal_floats(Value<Bytes> a, Value<Bytes> b) noexcept
    -> Value<Bytes> {
    return compare_floats<Bytes>(a, b, [](auto a, auto b) noexcept { return vceqq_f32(a, b); });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL less_floats(Value<Bytes> a, Value<Bytes> b) noexcept
    -> Value<Bytes> {
    return compare_floats<Bytes>(a, b, [](auto a, auto b) noexcept { return vcltq_f32(a, b); });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL less_equal_floats(Value<Bytes> a, Value<Bytes> b) noexcept
    -> Value<Bytes> {
    return compare_floats<Bytes>(a, b, [](auto a, auto b) noexcept { return vcleq_f32(a, b); });
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL
select(Value<Bytes> mask, Value<Bytes> yes, Value<Bytes> no) noexcept -> Value<Bytes> {
    if constexpr (Bytes == 16) {
        return vbslq_u8(mask, yes, no);
    } else {
        return {
            .low = vbslq_u8(mask.low, yes.low, no.low),
            .high = vbslq_u8(mask.high, yes.high, no.high)
        };
    }
}

template<std::size_t TableBytes, std::size_t IndexBytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL
lookup(Value<TableBytes> table, Value<IndexBytes> indices) noexcept -> Value<IndexBytes> {
    if constexpr (TableBytes == 16) {
        return map<IndexBytes>(indices, [table](auto chunk) noexcept {
            return vqtbl1q_u8(table, chunk);
        });
    } else {
        const auto pair = uint8x16x2_t {{table.low, table.high}};
        return map<IndexBytes>(indices, [pair](auto chunk) noexcept {
            return vqtbl2q_u8(pair, chunk);
        });
    }
}

template<std::size_t Bytes, std::size_t Count, bool Left>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL shift(Value<Bytes> a) noexcept -> Value<Bytes> {
    static_assert(Count < 8);
    if constexpr (Count == 0) {
        return a;
    } else {
        return map<Bytes>(a, [](auto chunk) noexcept {
            if constexpr (Left) {
                return vshlq_n_u8(chunk, Count);
            } else {
                return vshrq_n_u8(chunk, Count);
            }
        });
    }
}

template<std::size_t Bytes, bool Float>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL bits(Value<Bytes> a) noexcept -> std::uint32_t {
    constexpr auto chunk_bits = [](uint8x16_t chunk) noexcept -> std::uint32_t {
        if constexpr (Float) {
            static constexpr auto weights = std::array<std::uint32_t, 4> {1, 2, 4, 8};
            return vaddvq_u32(vandq_u32(vreinterpretq_u32_u8(chunk), vld1q_u32(weights.data())));
        } else {
            static constexpr auto weights =
                std::array<std::uint8_t, 8> {1, 2, 4, 8, 16, 32, 64, 128};
            const auto weight = vld1_u8(weights.data());
            const auto low = vaddv_u8(vand_u8(vget_low_u8(chunk), weight));
            const auto high = vaddv_u8(vand_u8(vget_high_u8(chunk), weight));
            return low | (static_cast<std::uint32_t>(high) << 8u);
        }
    };
    if constexpr (Bytes == 16) {
        return chunk_bits(a);
    } else {
        return chunk_bits(a.low) | (chunk_bits(a.high) << (Float ? 4u : 16u));
    }
}

CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL sparse_byte_mask(uint8x16_t chunk) noexcept
    -> std::uint64_t {
    // On little-endian targets the first byte lane occupies the low nibble.
    // The shift and narrow keep four bits from each zero or all-ones byte lane.
    return vget_lane_u64(vreinterpret_u64_u8(vshrn_n_u16(vreinterpretq_u16_u8(chunk), 4)), 0);
}

template<std::size_t Bytes, bool Float>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL first_or(Value<Bytes> a, std::size_t fallback) noexcept
    -> std::size_t {
    if constexpr (!Float && std::endian::native == std::endian::little) {
        std::uint64_t packed;
        std::size_t base = 0;
        if constexpr (Bytes == 16) {
            packed = sparse_byte_mask(a);
        } else {
            packed = sparse_byte_mask(a.low);
            if (packed == 0) {
                packed = sparse_byte_mask(a.high);
                base = 16;
            }
        }
        return packed == 0 ? fallback
                           : base + static_cast<std::size_t>(std::countr_zero(packed) / 4);
    } else {
        const auto packed = bits<Bytes, Float>(a);
        return packed == 0 ? fallback : static_cast<std::size_t>(std::countr_zero(packed));
    }
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL any(Value<Bytes> a) noexcept -> bool {
    if constexpr (Bytes == 16) {
        return vmaxvq_u8(a) != 0;
    } else {
        return vmaxvq_u8(vorrq_u8(a.low, a.high)) != 0;
    }
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL all(Value<Bytes> a) noexcept -> bool {
    if constexpr (Bytes == 16) {
        return vminvq_u8(a) == 255;
    } else {
        return vminvq_u8(vandq_u8(a.low, a.high)) == 255;
    }
}

template<std::size_t Bytes, bool Float>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL count(Value<Bytes> a) noexcept -> std::size_t {
    if constexpr (Float) {
        // Canonical floating mask lanes are 0 or -1 when read as signed integers.
        constexpr auto lanes = [](uint8x16_t chunk) noexcept {
            return vreinterpretq_s32_u8(chunk);
        };
        if constexpr (Bytes == 16) {
            return -vaddlvq_s32(lanes(a));
        } else {
            return -vaddlvq_s32(vaddq_s32(lanes(a.low), lanes(a.high)));
        }
    } else {
        // Canonical byte lanes are 0 or -1, so even 32 lanes fit in a signed byte.
        if constexpr (Bytes == 16) {
            return -vaddvq_s8(vreinterpretq_s8_u8(a));
        } else {
            return -vaddvq_s8(vaddq_s8(vreinterpretq_s8_u8(a.low), vreinterpretq_s8_u8(a.high)));
        }
    }
}

template<std::size_t Bytes>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL sum(Value<Bytes> a) noexcept -> std::size_t {
    if constexpr (Bytes == 16) {
        return vaddlvq_u8(a);
    } else {
        return vaddvq_u16(vaddq_u16(vpaddlq_u8(a.low), vpaddlq_u8(a.high)));
    }
}

// Offset is a byte offset in 1..Bytes-1; the public layer handles both ends.
template<std::size_t Bytes, std::size_t Offset>
CARVEN_SIMD_INLINE auto CARVEN_SIMD_CALL extract(Value<Bytes> a, Value<Bytes> b) noexcept
    -> Value<Bytes> {
    if constexpr (Bytes == 16) {
        return vextq_u8(a, b, Offset);
    } else if constexpr (Offset < 16) {
        return {.low = vextq_u8(a.low, a.high, Offset), .high = vextq_u8(a.high, b.low, Offset)};
    } else if constexpr (Offset == 16) {
        return {.low = a.high, .high = b.low};
    } else {
        return {
            .low = vextq_u8(a.high, b.low, Offset - 16),
            .high = vextq_u8(b.low, b.high, Offset - 16)
        };
    }
}

} // namespace carven::runtime::simd::neon::backend
