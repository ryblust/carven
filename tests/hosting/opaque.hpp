#pragma once

#include <cstddef>
#include <cstdint>
#include <utility>

namespace hosting_test {

struct Counts {
    std::size_t created = 0;
    std::size_t released = 0;
    std::size_t copies = 0;
    std::size_t moves = 0;
    std::size_t consumed = 0;
};

struct Counted {
    explicit Counted(Counts& counts, std::int32_t value) noexcept
        : counts(&counts), value(value) {
        ++counts.created;
    }

    ~Counted() noexcept {
        if (counts) ++counts->released;
    }

    Counted(const Counted& other) noexcept : counts(other.counts), value(other.value) {
        if (counts) ++counts->copies;
    }

    Counted(Counted&& other) noexcept
        : counts(std::exchange(other.counts, nullptr)), value(other.value) {
        if (counts) ++counts->moves;
    }

    Counts* counts;
    std::int32_t value;
};

} // namespace hosting_test
