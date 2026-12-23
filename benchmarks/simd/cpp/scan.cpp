#include <cstddef>
#include <cstdint>

#if defined(PRODUCTS_NEON)
#include <arm_neon.h>
#endif

extern "C" auto count_digits(const std::uint8_t* data, std::size_t size) noexcept -> std::size_t {
    std::size_t count = 0;
#if defined(PRODUCTS_NEON)
    const auto zero = vdupq_n_u8('0');
    const auto nine = vdupq_n_u8(9);
    while (size >= 64) {
        const auto groups = size / 64 < 255 ? size / 64 : 255;
        uint8x16_t lanes[4] = {};
        for (std::size_t group = 0; group < groups; ++group) {
            for (std::size_t lane = 0; lane < 4; ++lane) {
                const auto value = vld1q_u8(data + group * 64 + lane * 16);
                const auto mask = vcleq_u8(vsubq_u8(value, zero), nine);
                lanes[lane] = vsubq_u8(lanes[lane], mask);
            }
        }
        for (const auto lane : lanes) {
            count += vaddlvq_u8(lane);
        }
        data += groups * 64;
        size -= groups * 64;
    }
#endif
    for (std::size_t index = 0; index < size; ++index) {
        count += data[index] >= '0' && data[index] <= '9';
    }
    return count;
}

extern "C" auto count_floats(const float* data, std::size_t size, float threshold) noexcept
    -> std::size_t {
    std::size_t count = 0;
    for (std::size_t index = 0; index < size; ++index) {
        count += data[index] > threshold;
    }
    return count;
}
