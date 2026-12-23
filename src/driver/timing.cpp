#include "timing.hpp"

#include <carven/runtime/text/value.hpp>
#include <carven/std/compiler/timing.hpp>

#include <chrono>
#include <limits>
#include <optional>

namespace carven::driver::timing {
namespace {

using standard::toolchain::timing::Clock;
using standard::toolchain::timing::Session;
using standard::toolchain::timing::active_session;

struct CommandSession {
    Clock::time_point started = Clock::now();
    Session stages;
};

thread_local std::optional<CommandSession> session;

auto stop_stages(Clock::time_point stopped) noexcept -> void {
    active_session() = nullptr;
    for (auto& phase : session->stages.phases) {
        phase.stop(stopped);
    }
}

template<typename Phase>
auto parent_index(const Phase& phase) noexcept -> std::size_t {
    // A first-stage compiler may still use a seed SDK with flat timing rows.
    if constexpr (requires { phase.parent; }) {
        return phase.parent;
    }
    return std::numeric_limits<std::size_t>::max();
}

} // namespace

auto begin(bool stages) noexcept -> void {
    auto& command = session.emplace();
    active_session() = stages ? &command.stages : nullptr;
}

auto seal() noexcept -> void {
    if (active_session()) {
        stop_stages(Clock::now());
    }
}

auto finish() noexcept -> std::uint64_t {
    const auto stopped = Clock::now();
    if (active_session()) {
        stop_stages(stopped);
    }
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(stopped - session->started).count()
    );
}

auto phase_count() noexcept -> std::size_t {
    return session->stages.phases.size();
}

auto phase_label(std::size_t index) noexcept -> carven::runtime::String {
    return carven::runtime::String::from_str(session->stages.phases[index].label);
}

auto phase_parent(std::size_t index) noexcept -> std::size_t {
    return parent_index(session->stages.phases[index]);
}

auto phase_nanoseconds(std::size_t index) noexcept -> std::uint64_t {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(session->stages.phases[index].elapsed)
            .count()
    );
}

auto clear() noexcept -> void {
    active_session() = nullptr;
    session.reset();
}

} // namespace carven::driver::timing
