#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace carven::standard::toolchain::timing {

using Clock = std::chrono::steady_clock;
inline constexpr auto no_parent = std::numeric_limits<std::size_t>::max();

struct Phase {
    std::string label;
    std::size_t parent;
    Clock::duration elapsed {};
    std::optional<Clock::time_point> started;

    auto stop(Clock::time_point now) noexcept -> void {
        if (!started) {
            return;
        }
        elapsed += now - *started;
        started.reset();
    }
};

struct Session {
    std::vector<Phase> phases;
    std::vector<std::size_t> active;
};

// Native and interpreted build actions execute on the compiler's calling thread.
// Tools and subprocesses have no session unless their own driver enables it.
inline auto active_session() noexcept -> Session*& {
    static constinit thread_local Session* active = nullptr;
    return active;
}

inline auto begin_phase(std::string_view label) noexcept -> void {
    auto* const session = active_session();
    if (!session) {
        return;
    }
    const auto now = Clock::now();
    const auto parent = session->active.empty() ? no_parent : session->active.back();
    const auto phase = std::ranges::find_if(session->phases, [parent, label](const auto& row) {
        return row.parent == parent && row.label == label;
    });
    if (phase == session->phases.end()) {
        session->active.push_back(session->phases.size());
        session->phases.push_back({.label = std::string(label), .parent = parent, .started = now});
    } else {
        session->active.push_back(static_cast<std::size_t>(phase - session->phases.begin()));
        phase->started = now;
    }
}

inline auto end_phase(std::string_view label) noexcept -> void {
    auto* const session = active_session();
    if (!session || session->active.empty()) {
        return;
    }
    auto& phase = session->phases[session->active.back()];
    if (phase.label == label) {
        phase.stop(Clock::now());
        session->active.pop_back();
    }
}

} // namespace carven::standard::toolchain::timing
