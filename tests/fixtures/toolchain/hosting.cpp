#include <carven/hosting/entry.hpp>

#include <array>
#include <cstdint>
#include <iostream>
#include <variant>

// Built by the system compiler with only the installed Crafts and archive.
auto main() -> int {
    auto session = HostSession::load(
        "game",
        "fn score(points: i32) -> i32 => points + 10;",
        host_session_options()
    );
    if (!session) {
        std::cerr << session.error().message << '\n';
        return 1;
    }
    const auto points = std::array {HostValue(std::int32_t {100})};
    const auto task = session->submit("score", points);
    if (!task) {
        std::cerr << task.error().message << '\n';
        return 1;
    }
    while (session->poll(1) == HostSessionStatus::Runnable) {
    }
    const auto* result = task->result();
    const auto* value = result && *result ? std::get_if<HostValue>(&**result) : nullptr;
    const auto* score = value ? std::get_if<std::int32_t>(value) : nullptr;
    if (!score || *score != 110) {
        std::cerr << "Expected a score of 110 from the installed Hosting library\n";
        return 1;
    }
}
