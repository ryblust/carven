#include <cstddef>
#include <cstdint>

extern "C" auto score_tags(const std::uint8_t* data, std::size_t size) noexcept -> std::size_t {
    std::size_t count = 0;
    for (std::size_t index = 0; index < size; ++index) {
        switch (data[index]) {
            case 0: count += 3; break;
            case 1: count += 17; break;
            case 2: count += 5; break;
            case 3: count += 29; break;
            case 4: count += 11; break;
            case 5: count += 7; break;
            case 6: count += 23; break;
            default: count += 2; break;
        }
    }
    return count;
}
