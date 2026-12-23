#include <carven/api/live_gameplay/gameplay.hpp>
#include <carven/hosting/entry.hpp>

#include <array>
#include <cstdint>
#include <expected>
#include <iostream>
#include <string>
#include <string_view>
#include <variant>

namespace {

namespace game = carven::api::live_gameplay::gameplay;
using Move = carven::contract<&game::move_player>;
using Collide = carven::contract<&game::collide>;

struct World {
    std::int32_t x;
    std::int32_t wall;
};

auto call(HostSession& session, std::string_view name, std::int32_t x, std::int32_t input)
    -> std::expected<std::int32_t, std::string> {
    const auto task = session.submit(name, std::array {HostValue(x), HostValue(input)});
    if (!task) return std::unexpected(task.error().message);
    // Both rules are synchronous. No external waits or outstanding requests.
    while (session.poll(1) == HostSessionStatus::Runnable) {}
    const auto* result = task->result();
    if (!result) return std::unexpected("Rule did not finish");
    if (!*result) return std::unexpected(result->error().message);
    const auto* value = std::get_if<HostValue>(&**result);
    const auto* number = value ? std::get_if<std::int32_t>(value) : nullptr;
    if (!number) return std::unexpected("Rule did not return a position");
    return *number;
}

// Only the host commits a frame. The two rules get values, never a mutable world.
auto frame(HostSession& session, World& world, std::int32_t input) -> bool {
    const auto proposed = call(session, Move::source_name, world.x, input);
    if (!proposed) {
        std::cerr << proposed.error() << '\n';
        return false;
    }
    const auto next = call(session, Collide::source_name, *proposed, world.wall);
    if (!next || *next < 0 || *next > world.wall) {
        std::cerr << (next ? "Position outside world" : next.error()) << '\n';
        return false;
    }
    std::cout << world.x << " + input " << input << " -> " << *proposed << " -> " << *next << '\n';
    world.x = *next;
    return true;
}

} // namespace

auto replay_frames(std::istream& recording, std::string_view dash, std::string_view sprint) -> int {
    auto world = World {};
    auto inputs = std::array<std::int32_t, 4> {};
    recording >> world.x >> world.wall;
    for (auto& input : inputs) recording >> input;
    if (!recording || dash.empty() || sprint.empty()) {
        std::cerr << "Expected frames.txt, dash.cv and sprint.cv in live_gameplay/\n";
        return 1;
    }
    const auto entries = std::array {host_entry<&game::move_player>(), host_entry<&game::collide>()};
    auto options = host_session_options();
    options.entries = entries;
    auto session = HostSession::create(Move::source_module, options);
    if (!session) {
        std::cerr << session.error().message << '\n';
        return 1;
    }
    const auto native = session->snapshot_code();
    if (!native || !frame(*session, world, inputs[0])) return 1;

    constexpr auto both = std::array {Move::source_name, Collide::source_name};
    if (const auto update = session->reload(dash, both); !update) {
        std::cerr << update.error().message << '\n';
        return 1;
    }
    if (!frame(*session, world, inputs[1])) return 1;
    const auto checkpoint = session->snapshot_code();
    const auto saved = world;
    const auto strict = session->reload(sprint, both);
    if (!checkpoint || strict || strict.error().kind != HostErrorKind::Lookup) {
        std::cerr << (strict ? "Expected a movement-only update" : strict.error().message) << '\n';
        return 1;
    }
    std::cout << "Sprint requires dash collision\n";
    const auto partial = session->reload(sprint, std::array {Move::source_name});
    if (!partial) {
        std::cerr << partial.error().message << '\n';
        return 1;
    }
    if (!frame(*session, world, inputs[2]) || !frame(*session, world, inputs[3])) return 1;

    // Replay identical inputs from the same world, then switch just the code.
    if (!session->restore(*checkpoint)) return 1;
    world = saved;
    std::cout << "Replay with dash\n";
    if (!frame(*session, world, inputs[2]) || !frame(*session, world, inputs[3])) return 1;
    if (!session->restore(*native)) return 1;
    std::cout << "Resume native\n";
    return frame(*session, world, inputs[3]) ? 0 : 1;
}
