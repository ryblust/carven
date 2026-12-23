#include <carven/api/live_gameplay/gameplay.hpp>
#include <carven/hosting/entry.hpp>

#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>
#include <variant>

namespace {

namespace game = carven::api::live_gameplay::gameplay;
using Score = carven::contract<&game::score>;

auto source(const char* path) -> std::string {
    auto file = std::ifstream(path);
    return std::string(std::istreambuf_iterator<char>(file), {});
}

auto show(std::string_view label, const HostTask& task) -> bool {
    const auto* result = task.result();
    const auto* value = result && *result ? std::get_if<HostValue>(&**result) : nullptr;
    const auto* score = value ? std::get_if<std::int32_t>(value) : nullptr;
    if (!score) {
        return false;
    }
    std::cout << label << *score << '\n';
    return true;
}

auto fail(std::string_view message) -> int {
    std::cerr << message << '\n';
    return 1;
}

} // namespace

auto replay_frames(std::istream& recording, std::string_view dash, std::string_view sprint) -> int;

auto main(int argc, char** argv) -> int {
    if (argc == 2 && std::string_view(argv[1]) == "frames") {
        auto input = std::ifstream("live_gameplay/frames.txt");
        return replay_frames(input, source("live_gameplay/dash.cv"), source("live_gameplay/sprint.cv"));
    }
    if (argc != 1) return fail("Expected no arguments or frames");
    const auto entries = std::array {host_entry<&game::score>()};
    auto options = host_session_options();
    options.entries = entries;

    auto session = HostSession::create(Score::source_module, options);
    if (!session) {
        return fail(session.error().message);
    }

    const auto player = HostObjectRef::own(std::int32_t {1});
    auto pickup = session->subscribe(player, Score::source_name);
    if (!pickup) {
        return fail(pickup.error().message);
    }

    const auto points = std::array {HostValue(std::int32_t {100})};

    // Submission binds now. The queued event will bind on the first poll.
    const auto admitted = session->submit(Score::source_name, points);

    const auto queued = pickup->event().post(points);
    if (!admitted || !queued) {
        return fail("Cannot queue the first pickups");
    }

    const auto bonus = source("live_gameplay/bonus.cv");
    if (bonus.empty()) {
        return fail("Cannot read live_gameplay/bonus.cv");
    }

    constexpr auto required = std::array {Score::source_name};
    const auto update = session->reload(bonus, required);
    if (!update) {
        return fail(update.error().message);
    }

    const auto next = session->submit(Score::source_name, points);
    if (!next) {
        return fail(next.error().message);
    }

    const auto incompatible = source("live_gameplay/incompatible.cv");
    if (incompatible.empty()) {
        return fail("Cannot read live_gameplay/incompatible.cv");
    }

    const auto rejected = session->reload(incompatible, required);
    if (rejected || rejected.error().kind != HostErrorKind::Signature) {
        return fail("Expected an incompatible score signature");
    }

    const auto retained = session->submit(Score::source_name, points);
    if (!retained) {
        return fail(retained.error().message);
    }

    while (session->poll(1) == HostSessionStatus::Runnable);

    if (!show("Submitted before reload: ", *admitted)
        || !show("Queued before reload: ", *queued)
        || !show("Submitted after reload: ", *next)
        || !show("After signature rejection: ", *retained)) {
        return fail("Expected four completed scores");
    }
}
