#pragma once

#include <carven/runtime/execution/execution.hpp>
#include <carven/runtime/text/string.hpp>

#include <cstdint>
#include <memory>
#include <type_traits>
#include <utility>

namespace carven::testing::fixtures::interop {

struct Packet final {
    std::int32_t value;

    auto add(std::int32_t amount) noexcept -> void { value += amount; }

    auto label() const noexcept -> carven::runtime::String {
        return carven::runtime::String::from_str("ready");
    }
};

static_assert(std::is_trivially_copy_constructible_v<Packet>);
static_assert(std::is_trivially_destructible_v<Packet>);

inline auto packet_address(Packet& packet) noexcept -> std::uint64_t {
    return reinterpret_cast<std::uintptr_t>(std::addressof(packet));
}

inline auto same_packet(const Packet& packet, std::uint64_t original) noexcept
    -> carven::runtime::execution::AsyncOperation<bool> {
    co_return carven::runtime::execution::Completion<bool>::success(
        reinterpret_cast<std::uintptr_t>(std::addressof(packet)) == original
    );
}

inline auto make(std::int32_t first, std::int32_t second) noexcept -> Packet {
    return {first * 10 + second};
}

inline auto number() noexcept -> std::int32_t {
    return 7;
}

inline auto touch(std::int32_t& value) noexcept -> void {
    value += 2;
}

inline auto snapshot(const Packet& first, std::int32_t) noexcept -> std::int32_t {
    return first.value;
}

inline auto reset(Packet& packet, std::int32_t value) noexcept -> std::int32_t {
    packet.value = value;
    return 0;
}

inline std::int32_t cold_created_count = 0;
inline std::int32_t cold_started_count = 0;
inline std::int32_t cold_destroyed_count = 0;

class ColdLease final {
    bool active;

public:
    ColdLease() noexcept
        : active(true) {}

    ColdLease(const ColdLease&) = delete;

    ColdLease(ColdLease&& other) noexcept
        : active(std::exchange(other.active, false)) {}

    auto operator=(const ColdLease&) -> ColdLease& = delete;
    auto operator=(ColdLease&&) -> ColdLease& = delete;

    ~ColdLease() noexcept {
        if (active) {
            ++cold_destroyed_count;
        }
    }
};

inline auto cold_value([[maybe_unused]] ColdLease lease) noexcept
    -> carven::runtime::execution::AsyncOperation<std::int32_t> {
    ++cold_started_count;
    co_return carven::runtime::execution::Completion<std::int32_t>::success(7);
}

inline auto make_cold() noexcept -> carven::runtime::execution::AsyncOperation<std::int32_t> {
    ++cold_created_count;
    return cold_value(ColdLease {});
}

template<typename Failure>
auto cold_failure([[maybe_unused]] ColdLease lease) noexcept
    -> carven::runtime::execution::AsyncOperation<std::int32_t, Failure> {
    ++cold_started_count;
    co_return carven::runtime::execution::Completion<std::int32_t, Failure>::success(17);
}

template<typename Failure>
auto make_cold_failure() noexcept
    -> carven::runtime::execution::AsyncOperation<std::int32_t, Failure> {
    ++cold_created_count;
    return cold_failure<Failure>(ColdLease {});
}

inline auto cold_void([[maybe_unused]] ColdLease lease) noexcept
    -> carven::runtime::execution::AsyncOperation<void> {
    ++cold_started_count;
    co_return carven::runtime::execution::Completion<void>::success();
}

inline auto make_cold_void() noexcept -> carven::runtime::execution::AsyncOperation<void> {
    ++cold_created_count;
    return cold_void(ColdLease {});
}

inline auto cold_created() noexcept -> std::int32_t {
    return cold_created_count;
}

inline auto cold_started() noexcept -> std::int32_t {
    return cold_started_count;
}

inline auto cold_destroyed() noexcept -> std::int32_t {
    return cold_destroyed_count;
}

inline auto cold_status(const carven::runtime::execution::AsyncOperation<std::int32_t>&) noexcept
    -> std::int32_t {
    return cold_started_count;
}

} // namespace carven::testing::fixtures::interop

inline auto global_number() noexcept -> std::int32_t {
    return 4;
}

inline auto declared_default() noexcept -> std::int32_t {
    return 5;
}
