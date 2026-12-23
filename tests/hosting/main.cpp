#include "shape.hpp"

#include "carven/api/tests/hosting/compiled.hpp"
#include "carven/providers/tests/hosting/compiled.hpp"
#include "carven/providers/tests/hosting/pending.hpp"

#include <carven/hosting/entry.hpp>
#include <carven/hosting/service.hpp>
#include <carven/runtime/hosting/async.hpp>

#include <array>
#include <chrono>
#include <concepts>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <variant>
#include <vector>

namespace carven::providers::tests::hosting::compiled {

auto read::invoke(read::Argument<0> code) noexcept -> read::Completion {
    return read::service(code);
}

auto request::invoke(request::Argument<0> code) noexcept -> request::Completion {
    return request::service(code);
}

auto sample::invoke() noexcept -> sample::Completion {
    return sample::service();
}

auto consume::invoke(consume::Argument<0> value) noexcept -> consume::Completion {
    return consume::service(std::move(value));
}

} // namespace carven::providers::tests::hosting::compiled

namespace carven::providers::tests::hosting::pending {

auto request_value::invoke(request_value::Argument<0> key) noexcept -> request_value::Completion {
    return request_value::service(key);
}

auto checked_value::invoke(checked_value::Argument<0> accepted) noexcept
    -> checked_value::Completion {
    return checked_value::service(accepted);
}

auto record_value::invoke(record_value::Argument<0> code) noexcept -> record_value::Completion {
    return record_value::service(code);
}

} // namespace carven::providers::tests::hosting::pending

namespace {

auto failed(std::string_view message) -> int {
    std::cerr << "hosting: " << message << '\n';
    return 1;
}

using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;
namespace providers = carven::providers::tests::hosting::pending;
namespace provider = providers::request_value;
namespace checked_provider = providers::checked_value;
namespace record_provider = providers::record_value;
using Request = HostRequest<provider::Result>;
struct RequestLog {
    std::map<provider::Parameter<0>, Request> pending;
    std::vector<std::uint64_t> cancelled;
};

using CheckedResponse = checked_provider::Completion;

auto receive(void* state, provider::Parameter<0> key, Request request) noexcept -> void {
    static_cast<RequestLog*>(state)->pending.emplace(key, std::move(request));
}

auto release_request(void* state, std::uint64_t id) noexcept -> void {
    static_cast<RequestLog*>(state)->cancelled.push_back(id);
}

auto checked_value(void*, checked_provider::Argument<0> accepted) noexcept -> CheckedResponse {
    if (accepted) return CheckedResponse::success(42);
    return CheckedResponse::failure(providers::RejectedRequest {.code = 17});
}

auto record_value(void*, record_provider::Argument<0> code) noexcept -> record_provider::Result {
    return {.code = code + 1, .accepted = true};
}

auto pump(HostSession& session) -> HostSessionStatus {
    const auto deadline = Clock::now() + 2s;
    auto status = session.poll(1);
    while (status == HostSessionStatus::Runnable && Clock::now() < deadline) {
        status = session.poll(1);
    }
    return status;
}

auto source(std::string module, std::string path) -> HostSource {
    auto file = std::ifstream(path);
    auto text = std::string(std::istreambuf_iterator<char>(file), {});
    return {std::move(module), std::move(path), std::move(text)};
}

auto integer_result(const HostTask& task) -> std::optional<std::int32_t> {
    const auto* result = task.result();
    const auto* value = result && *result ? std::get_if<HostValue>(&**result) : nullptr;
    const auto* number = value ? std::get_if<std::int32_t>(value) : nullptr;
    if (!number) return std::nullopt;
    return *number;
}

auto returned(const HostTask& task, std::int32_t expected) -> bool {
    return integer_result(task) == expected;
}

auto compiled_entries() -> int {
    namespace compiled = carven::api::tests::hosting::compiled;
    namespace bindings = carven::providers::tests::hosting::compiled;
    // The two async functions share an ABI but must dispatch to distinct implementations.
    static_assert(std::same_as<decltype(&compiled::later), decltype(&compiled::requested)>);
    constexpr auto module = carven::contract<&compiled::answer>::source_module;
    const auto entries = std::array {
        host_entry<&compiled::answer>(),
        host_entry<&compiled::later>(),
        host_entry<&compiled::requested>(),
    };
    auto reads = std::size_t {0};
    const auto read_value = bindings::read::service.bind(
        &reads, [](void* state, std::int32_t code) noexcept {
            ++*static_cast<std::size_t*>(state);
            return code;
        }
    );
    // The same checked source and typed service must observe the permissions
    // of each actual session. Finding a declaration never authorizes its use.
    constexpr auto candidate = R"cv(
private import(cpp) fn read(code: i32) -> i32;
fn probe() -> i32 => read(42);
)cv";
    const auto restricted = std::array {
        host_service(read_value).with_static_execution(HostServiceEffects::Environment),
    };
    for (const bool enabled : {false, true, false}) {
        auto access = host_session_options();
        access.services = restricted;
        access.calls.allow_host_effects = enabled;
        auto sandbox = HostSession::load(module, candidate, access);
        if (!sandbox) return failed(sandbox.error().message);
        const auto before = reads;
        const auto probe = sandbox->submit("probe", {});
        if (!probe || pump(*sandbox) != HostSessionStatus::Idle || !probe->result()) {
            return failed("permission probe did not finish");
        }
        const auto& result = *probe->result();
        if (enabled) {
            if (!returned(*probe, 42) || reads != before + 1) return failed("authorized service");
        } else if (result || result.error().kind != HostErrorKind::Execution || reads != before) {
            return failed("a denied operation reached the registered service");
        }
    }
    reads = 0;
    auto log = RequestLog {};
    auto& requests = log.pending;
    const auto denied = checked_provider::service.bind(nullptr, checked_value);
    const auto services = std::array {
        host_service(read_value),
        host_service(denied).with_static_execution(HostServiceEffects::Environment),
        host_async_service<receive, release_request>(bindings::request::service, &log),
    };
    auto options = host_session_options();
    options.entries = entries;
    options.services = services;
    auto session = HostSession::create(module, options);
    if (!session) return failed(session.error().message);

    const auto original = session->snapshot_code();
    if (!original) return failed(original.error().message);
    const auto object = HostObjectRef::own(std::int32_t {0});
    auto subscription = session->subscribe(object, "answer");
    if (!subscription) return failed(subscription.error().message);
    const auto arguments = std::array {HostValue(HostRecord {
        .module_path = std::string(module),
        .name = "Ticket",
        .fields = {{.name = "code", .value = std::int32_t {20}}},
    })};
    const auto inputs = std::array {HostValue(std::int32_t {7})};
    const auto old = session->submit("answer", arguments);
    const auto async = session->submit("later", inputs);
    const auto cancelled = session->submit("later", inputs);
    const auto event = subscription->event().post(arguments);
    if (!old || !async || !cancelled || !event) return failed("compiled entries must admit calls");
    cancelled->cancel();

    auto failed_reload = session->reload(R"cv(
struct Ticket { code: i32 }
fn answer(ticket: Ticket) -> i32 => 99;
async fn later(value: bool) -> i32 => if value { 1 } else { 0 };
)cv");
    if (failed_reload || failed_reload.error().kind != HostErrorKind::Signature) {
        return failed("one incompatible entry must reject the full replacement");
    }
    constexpr auto required = std::array {std::string_view("answer"), std::string_view("later")};
    constexpr auto partial = R"cv(
struct Ticket { code: i32 }
fn answer(ticket: Ticket) -> i32 => ticket.code + 2;
)cv";
    for (const auto suffix : {"", "private async fn later(value: i32) -> i32 => value;"}) {
        const auto rejected = session->reload(std::string(partial) + suffix, required);
        if (rejected || rejected.error().kind != HostErrorKind::Lookup
            || rejected.error().message.find("later") == std::string::npos) {
            return failed("missing and private required entries must reject the entire candidate");
        }
    }
    const auto retained = session->submit("answer", arguments);
    const auto reloaded = session->reload(partial);
    if (!reloaded) return failed(reloaded.error().message);
    const auto next = session->submit("answer", arguments);
    if (!retained || !next || pump(*session) != HostSessionStatus::Idle
        || !returned(*old, 21) || !returned(*retained, 21) || !returned(*next, 22)
        || !returned(*event, 22) || !returned(*async, 14) || reads != 2) {
        return failed("admitted calls and queued events must observe their selected implementations");
    }
    const auto* completion = cancelled->result();
    if (!completion || !*completion || !std::holds_alternative<HostCancelled>(**completion)) {
        return failed("cancelling a compiled entry before dispatch must skip its body");
    }
    const auto omitted = session->submit("later", inputs);
    if (!omitted || pump(*session) != HostSessionStatus::Idle || !returned(*omitted, 14)) {
        return failed("omitted entries must retain the registered implementation");
    }
    const auto waiting = session->submit("requested", inputs);
    if (!waiting || pump(*session) != HostSessionStatus::Waiting || !requests.contains(7)) {
        return failed("a compiled async entry must start the selected provider");
    }
    auto resolutions = 0;
    const auto resolver = HostSourceResolver {
        .context = &resolutions,
        .resolve = [](void* context, std::string_view name) noexcept
            -> std::expected<std::optional<HostSource>, HostError> {
            if (name != "tests.hosting.bonus") return std::nullopt;
            const auto first = ++*static_cast<int*>(context) == 1;
            return HostSource {
                std::string(name), "bonus.cv",
                first ? "fn bonus() -> i32 => 100;" : "fn bonus() -> i32 => 999;"
            };
        }
    };
    const auto batch = std::array {HostSource {std::string(module), "compiled.cv", R"cv(
import .bonus using bonus;
async fn requested(code: i32) -> i32 => code + bonus();
fn version() -> i32 => bonus();
)cv"}};
    constexpr auto names = std::array {std::string_view("requested"), std::string_view("version")};
    const auto changed = session->reload(batch, resolver, names);
    if (!changed) return failed(changed.error().message);
    const auto latest = session->submit("requested", inputs);
    const auto version = session->submit("version", {});
    if (resolutions != 1 || !latest || !version || pump(*session) != HostSessionStatus::Waiting
        || !returned(*latest, 107) || !returned(*version, 100) || waiting->result()) {
        return failed("publish the checked dependency snapshot without rebinding a waiting call");
    }
    if (!requests.at(7).complete(31) || pump(*session) != HostSessionStatus::Idle
        || !returned(*waiting, 31)) {
        return failed("a compiled async entry must resume with its provider's reply");
    }
    const auto absent = session->reload("fn other() {}", names);
    const auto kept = session->submit("version", {});
    if (absent || absent.error().kind != HostErrorKind::Lookup || !kept
        || pump(*session) != HostSessionStatus::Idle || !returned(*kept, 100)) {
        return failed("a missing source-only entry must retain the previous program");
    }

    // The latest source owns requested and version, but answer came from an earlier reload.
    const auto mixed = session->snapshot_code();
    auto other = HostSession::create(module, options);
    if (!mixed || !other || other->restore(*mixed)) {
        return failed("code must not cross sessions, even with identical contracts");
    }
    const auto bound = session->submit("answer", arguments);
    const auto queued = subscription->event().post(arguments);
    if (!bound || !queued || !session->restore(*original) || session->submit("version", {})
        || pump(*session) != HostSessionStatus::Idle || !returned(*bound, 22)
        || !returned(*queued, 21) || reads != 3) {
        return failed("restore must preserve admitted calls and rebind events at dispatch");
    }
    if (!session->restore(*mixed)) return failed("restore the mixed code snapshot");
    const auto inherited = session->submit("answer", arguments);
    const auto current = session->submit("requested", inputs);
    const auto helper = session->submit("version", {});
    if (!inherited || !current || !helper || pump(*session) != HostSessionStatus::Idle
        || !returned(*inherited, 22) || !returned(*current, 107) || !returned(*helper, 100)
        || resolutions != 1 || reads != 3) {
        return failed("restore all bindings without reloading dependencies or replaying services");
    }
    session->close();
    if (session->restore(*mixed) || session->snapshot_code()) {
        return failed("a snapshot cannot revive a closed session");
    }
    return 0;
}

auto static_lengths(HostOutput output, std::string& captured) -> int {
    auto options = host_session_options();
    options.calls.output = output;
    auto session = HostSession::create("lengths", options);
    if (!session) return failed(session.error().message);
    constexpr auto declarations = std::array {
        "var v: [i32; n(size)] = {};",
        "const b = n(size); var v: [i32; b] = {};",
    };
    for (const auto declaration : declarations) {
        const auto candidate = [declaration](int size) {
            return "private const size = " + std::to_string(size) + R"cv(;
private const fn n(x: i32) -> i32 {
    print(x);
    assert(x > 0, "invalid length");
    return x;
}
const {
    const a = n(1);
    )cv" + declaration + R"cv(
    const c = n(3);
}
fn current() -> i32 => size;
)cv";
        };
        captured.clear();
        const auto loaded = session->reload(candidate(2));
        if (!loaded) return failed(loaded.error().message);
        const auto saved = session->snapshot_code();
        if (!saved || captured != "123") return failed("load must publish local lengths in order");
        captured.clear();
        const auto rejected = session->reload(candidate(0));
        if (rejected || rejected.error().kind != HostErrorKind::Analysis
            || !rejected.error().message.contains("invalid length") || captured != "10") {
            return failed("a failed length must publish only its static output prefix");
        }
        const auto retained = session->submit("current", {});
        if (!retained || !session->restore(*saved) || pump(*session) != HostSessionStatus::Idle
            || !returned(*retained, 2) || captured != "10") {
            return failed("restore must not replay static output");
        }
    }
    return 0;
}

auto subscription_lifetime() -> int {
    auto session = HostSession::load(
        "events", "fn tick(x: i32) -> i32 => x + 2;", host_session_options()
    );
    if (!session) return failed(session.error().message);
    auto resource = std::make_shared<int>(1);
    const auto observer = std::weak_ptr(resource);
    auto subscription = session->subscribe(HostObjectRef::own(std::move(resource)), "tick");
    if (!subscription || observer.expired()) return failed("retain the active event owner");
    auto position = std::int32_t {6};
    auto owner = HostObject(position);
    auto borrowed = session->subscribe(owner.reference(), "tick");
    if (!borrowed) return failed("subscribe a live object");
    const auto saved = session->snapshot_code();
    constexpr auto required = std::array {std::string_view("tick")};
    if (!saved || !session->reload("fn tick(x: i32) -> i32 => x + 100;", required)) {
        return failed("reload a compatible rule that proposes an invalid position");
    }
    const auto frame = [&]() -> std::optional<std::int32_t> {
        const auto call = session->submit("tick", std::array {HostValue(position)});
        if (!call || pump(*session) != HostSessionStatus::Idle) return std::nullopt;
        const auto proposed = integer_result(*call);
        if (proposed && *proposed >= 0 && *proposed <= 10) position = *proposed;
        return proposed;
    };
    if (frame() != 106 || position != 6) return failed("reject an out-of-bounds frame");
    const auto input = std::array {HostValue(position)};
    const auto before = borrowed->event().post(input);
    owner.invalidate();
    if (!before || !before->result() || !*before->result()
        || !std::holds_alternative<HostCancelled>(**before->result()) || borrowed->event().post(input)
        || session->subscribe(owner.reference(), "tick")) {
        return failed("a retired object cannot leave a dispatchable event");
    }
    const auto event = subscription->event();
    const auto queued = event.post(input);
    subscription->cancel();
    subscription->cancel();
    if (!observer.expired() || event.post(input) || !queued || !queued->result()
        || !*queued->result() || !std::holds_alternative<HostCancelled>(**queued->result())
        || session->active_count() != 0) {
        return failed("cancelling a subscription must release its owner and revoke queued work");
    }
    if (!session->restore(*saved) || frame() != 8 || position != 8) {
        return failed("retry the rejected frame from the last committed position");
    }
    if (borrowed->event().post(input) || event.post(input) || !observer.expired()
        || session->active_count() != 0) {
        return failed("restoring code must not revive retired objects or cancelled subscriptions");
    }
    return 0;
}

auto registry_reload(HostSession& session, hosting_test::Counts& counts, RequestLog& log) -> int {
    namespace bindings = carven::providers::tests::hosting::compiled;
    constexpr auto module = bindings::request::source_module;
    auto batch = std::array {
        HostSource {std::string(module), "compiled.cv", R"cv(
import .schema using { Message, version }
import examples.registry.catalog using register;
import std::meta using { CaseInfo, active_case, construct }
import "opaque.hpp" using hosting_test::Counted;

private import(cpp) fn sample() -> Counted;
private import(cpp) fn consume(&&value: Counted) -> i32;
private import(cpp) async fn request(code: i32) -> i32;

private const fn tag(c: CaseInfo) -> i32 =>
    match c.name {
        "Work" => 41,
        "Ping" => 16,
        "Added" | "Duplicate" => 42,
        _ => { assert(false, "missing protocol key"); },
    };

private const messages = register<Message, i32>(tag);

async fn deliver(key: i32, ticket: i32) -> i32 {
    const for entry in messages {
        if entry.key == key {
            const if entry.payload_count == 0 {
                let empty = construct<Message>(entry.index, ());
                return if active_case(empty).name == "Added" { version } else { 0 };
            } else {
                let owner = sample();
                let reply = await request(ticket);
                let message = construct<Message>(entry.index, (reply,));
                return match message {
                    .Work(value) => consume(&&owner) + value + version,
                    _ => -2,
                };
            }
        }
    }
    return -1;
}
)cv"},
        HostSource {"tests.hosting.schema", "schema.cv",
                    "enum Message { Work(i32), Ping } const version = 1;"},
        source("examples.registry.catalog", "examples/registry/catalog.cv"),
        source("crafts.carven.std.meta", "crafts/carven/std/meta.cv"),
    };
    const auto loaded = session.reload(batch);
    if (!loaded) return failed(loaded.error().message);
    const auto saved = session.snapshot_code();
    const auto submit = [&](std::int32_t key, std::int32_t ticket) {
        return session.submit("deliver", std::array {HostValue(key), HostValue(ticket)});
    };
    const auto running = submit(41, 1);
    const auto cancelled = submit(41, 2);
    if (!saved || !running || !cancelled || pump(session) != HostSessionStatus::Waiting
        || counts.created != 2 || counts.released != 0 || log.pending.size() != 2) {
        return failed("each suspended registry call must retain one carrier");
    }

    batch[1].text = "enum Message { Ping, Added, Work(i32) } const version = 2;";
    const auto updated = session.reload(batch);
    if (!updated) return failed(updated.error().message);
    batch[1].text = "enum Message { Ping, Added, Duplicate, Work(i32) } const version = 3;";
    const auto rejected = session.reload(batch);
    const auto added = submit(42, 3);
    const auto fresh = submit(41, 4);
    if (rejected || rejected.error().kind != HostErrorKind::Analysis
        || !rejected.error().message.contains("duplicate protocol key") || !added || !fresh
        || pump(session) != HostSessionStatus::Waiting || !returned(*added, 2)
        || counts.created != 3 || counts.released != 0 || !log.pending.contains(4)) {
        return failed("duplicate protocol keys must leave the reordered registry active");
    }

    if (!session.restore(*saved)) return failed("restore the original registry");
    const auto unknown = submit(42, 5);
    cancelled->cancel();
    if (!unknown || pump(session) != HostSessionStatus::Waiting || !returned(*unknown, -1)
        || !cancelled->result() || !*cancelled->result()
        || !std::holds_alternative<HostCancelled>(**cancelled->result())
        || counts.created != 3 || counts.released != 1 || log.pending.size() != 3
        || !log.pending.contains(2)
        || log.cancelled != std::vector {log.pending.at(2).id()} || log.pending.at(2).complete(8)) {
        return failed("rollback must drop the new key and cancellation must release one carrier");
    }
    // A provider reply may belong to the second waiting root. Poll both before checking.
    if (!log.pending.at(4).complete(20)) return failed("resume the newer registry");
    session.poll(session.active_count());
    if (pump(session) != HostSessionStatus::Waiting || !returned(*fresh, 39)
        || counts.released != 2 || running->result()) {
        return failed("the newer call must keep version 2 after restoring version 1");
    }
    if (!log.pending.contains(1) || !log.pending.at(1).complete(10)
        || pump(session) != HostSessionStatus::Idle
        || !returned(*running, 28) || counts.released != 3 || counts.consumed != 2
        || counts.copies != 0) {
        return failed("resume each suspended call against its own registry and release once");
    }
    return 0;
}

auto opaque_copy_take() -> int {
    namespace compiled = carven::api::tests::hosting::compiled;
    namespace bindings = carven::providers::tests::hosting::compiled;
    auto counts = hosting_test::Counts {};
    const auto sample = bindings::sample::service.bind(&counts, [](void* state) noexcept {
        return hosting_test::Counted(*static_cast<hosting_test::Counts*>(state), 17);
    });
    const auto consume = bindings::consume::service.bind(
        nullptr, [](void*, bindings::consume::Argument<0> value) noexcept {
            // The caller supplies the owned carrier. Retain it by moving.
            const auto owned = hosting_test::Counted(std::move(value));
            ++owned.counts->consumed;
            return owned.value;
        }
    );
    const auto entries = std::array {host_entry<&compiled::copied_carrier>()};
    auto log = RequestLog {};
    const auto services = std::array {
        host_service(sample),
        host_service(consume),
        host_async_service<receive, release_request>(bindings::request::service, &log),
    };
    auto options = host_session_options();
    options.entries = entries;
    options.services = services;
    constexpr auto module = carven::contract<&compiled::copied_carrier>::source_module;
    auto session = HostSession::create(module, options);
    if (!session) return failed(session.error().message);

    const auto verify = [&](std::int32_t expected) -> bool {
        counts = {};
        const auto task = session->submit("copied_carrier", {});
        return task && pump(*session) == HostSessionStatus::Idle && returned(*task, expected)
            && counts.created == 1 && counts.copies == 1 && counts.moves >= 2
            && counts.consumed == 2 && counts.released == 2;
    };
    if (!verify(17)) return failed("compiled opaque Copy and Take must create only the explicit copy");

    const auto replacement = session->reload(R"cv(
import "opaque.hpp" using hosting_test::Counted;
private import(cpp) fn sample() -> Counted;
private import(cpp) fn consume(&&value: Counted) -> i32;
fn copied_carrier() -> i32 {
    let original = sample();
    let duplicate = original;
    let _ = consume(&&original);
    return consume(&&duplicate) + 1;
}
)cv");
    if (!replacement) return failed(replacement.error().message);
    if (!verify(18)) return failed("reloaded opaque Copy and Take must create only the explicit copy");
    counts = {};
    return registry_reload(*session, counts, log);
}

auto typed_failure(HostSession& session, const std::array<HostSource, 2>& inputs) -> int {
    const auto accepted = std::array {HostValue(true)};
    const auto rejected = std::array {HostValue(false)};
    const auto success = session.submit("checked", accepted);
    const auto failure = session.submit("checked", rejected);
    const auto caught = session.submit("recover", {});
    if (!success || !failure || !caught || pump(session) != HostSessionStatus::Idle
        || !returned(*success, 42) || !returned(*caught, 17)) {
        return failed("a synchronous provider must return normally and raise a catchable failure");
    }
    const auto* result = failure->result();
    const auto* raised = result && *result ? std::get_if<HostFailure>(&**result) : nullptr;
    const auto* record = raised ? std::get_if<HostRecord>(&raised->payload()) : nullptr;
    const auto* field = record ? record->field("code") : nullptr;
    const auto* code = field ? std::get_if<std::int32_t>(field) : nullptr;
    if (!raised || raised->module_path() != checked_provider::source_module
        || raised->name() != "RejectedRequest" || !code || *code != 17) {
        return failed("an uncaught provider failure must preserve its nominal type and payload");
    }
    auto changed = inputs;
    constexpr auto field_type = std::string_view("code: i32");
    const auto at = changed[0].text.find(field_type);
    if (at == std::string::npos) return failed("provider failure field is missing");
    changed[0].text.replace(at, field_type.size(), "code: u32");
    const auto replacement = session.reload(changed);
    const auto retained = session.submit("recover", {});
    if (replacement || replacement.error().kind != HostErrorKind::Signature || !retained
        || pump(session) != HostSessionStatus::Idle || !returned(*retained, 17)) {
        return failed("reload must reject a conflicting failure shape and retain the old binding");
    }
    return 0;
}

auto scheduling() -> int {
    auto log = RequestLog {};
    auto& requests = log.pending;
    const auto checked = checked_provider::service.bind(nullptr, checked_value);
    const auto record = record_provider::service.bind(nullptr, record_value);
    const auto services = std::array {
        host_async_service<receive, release_request>(provider::service, &log),
        host_service(checked),
        host_service(record),
    };
    auto options = host_session_options();
    options.services = services;
    options.calls.allow_host_effects = true;
    const auto inputs = std::array {
        source(std::string(provider::source_module), "tests/hosting/pending.cv"),
        source("crafts.carven.std.time", "crafts/carven/std/time.cv")
    };
    auto session = HostSession::load(provider::source_module, inputs, options);
    if (!session) {
        return failed(session.error().message);
    }

    const auto argument = std::array {HostValue(std::int32_t {41})};
    const auto supplied = session->submit("record_code", argument);
    if (!supplied || pump(*session) != HostSessionStatus::Idle || !returned(*supplied, 42)) {
        return failed("a native provider's record must reach the source call as its declared value");
    }

    auto pair = session->submit("pair", {});
    if (!pair
        || session->poll(0) != HostSessionStatus::Runnable
        || !requests.empty()
        || pump(*session) != HostSessionStatus::Waiting
        || !requests.contains(1)
        || !requests.contains(2)) {
        return failed("both siblings must reach the provider when the host polls");
    }
    if (!requests.at(2).complete(7)
        || pump(*session) != HostSessionStatus::Waiting
        || pair->result()
        || !requests.at(1).complete(4)
        || pump(*session) != HostSessionStatus::Idle
        || !returned(*pair, 47)) {
        return failed("out-of-order replies must resume their own waiting children");
    }

    requests.clear();
    pair = session->submit("pair", {});
    if (!pair
        || pump(*session) != HostSessionStatus::Waiting
        || !requests.contains(1)
        || !requests.contains(2)) {
        return failed("cancellation needs two outstanding requests");
    }
    pair->cancel();
    if (pump(*session) != HostSessionStatus::Idle
        || !pair->result()
        || !*pair->result()
        || !std::holds_alternative<HostCancelled>(**pair->result())
        || requests.at(1).complete(1)
        || requests.at(2).complete(2)) {
        return failed("cancelling the root must drain both providers and reject late replies");
    }

    auto timed = session->submit("timed", {});
    if (!timed) {
        return failed(timed.error().message);
    }
    const auto deadline = Clock::now() + 2s;
    while (!timed->result() && Clock::now() < deadline) {
        if (pump(*session) == HostSessionStatus::Waiting) {
            std::this_thread::sleep_for(1ms);
        }
    }
    if (timed->result() && !*timed->result()) {
        return failed(timed->result()->error().message);
    }
    if (!returned(*timed, 7) || !requests.contains(3) || requests.at(3).complete(9)) {
        return failed("a timer must wake its child while an unanswered sibling is cancelled");
    }
    if (const auto result = typed_failure(*session, inputs)) return result;

    // Both calls enter the old source program. Reload drops its last session
    // reference while their provider replies are still outstanding.
    requests.clear();
    constexpr auto pending = R"cv(
private import(cpp) async fn request_value(key: i32) -> i32;
async fn wait_for(key: i32) -> i32 => await request_value(key) + 1;
)cv";
    const auto loaded = session->reload(pending);
    if (!loaded) return failed(loaded.error().message);
    const auto running = session->submit("wait_for", argument);
    const auto cancelled = session->submit("wait_for", std::array {HostValue(std::int32_t {3})});
    if (!running || !cancelled || pump(*session) != HostSessionStatus::Waiting
        || !requests.contains(41) || !requests.contains(3)) {
        return failed("old source calls must wait on their own requests");
    }
    constexpr auto required = std::array {std::string_view("wait_for")};
    const auto updated = session->reload("async fn wait_for(key: i32) -> i32 => 99;", required);
    if (!updated) return failed(updated.error().message);
    cancelled->cancel();
    const auto fresh = session->submit("wait_for", argument);
    if (!fresh || pump(*session) != HostSessionStatus::Waiting || !returned(*fresh, 99)
        || !cancelled->result() || !*cancelled->result()
        || !std::holds_alternative<HostCancelled>(**cancelled->result())
        || requests.at(3).complete(5)) {
        return failed("cancel an old call and reject its late reply after reload");
    }
    if (!requests.at(41).complete(57)
        || pump(*session) != HostSessionStatus::Idle || !returned(*running, 58)
        || session->active_count() != 0) {
        return failed("a suspended source call must resume in its original program");
    }

    const auto fallback = session->snapshot_code();
    log.cancelled.clear();
    requests.clear();
    if (!fallback || !session->reload(pending, required)) return failed("load waiting provider");
    const auto first = session->submit("wait_for", argument);
    const auto last = session->submit("wait_for", std::array {HostValue(std::int32_t {3})});
    if (!first || !last || pump(*session) != HostSessionStatus::Waiting
        || requests.size() != 2 || !session->restore(*fallback)) {
        return failed("restore with live provider calls");
    }
    const auto resumed = session->submit("wait_for", argument);
    first->cancel();
    first->cancel();
    if (!resumed || pump(*session) != HostSessionStatus::Waiting || !returned(*resumed, 99)
        || log.cancelled != std::vector {requests.at(41).id()} || requests.at(41).complete(7)
        || !requests.at(3).active()) {
        return failed("explicit cancellation after restore must release only the selected request, exactly once");
    }
    session->close();
    session->close();
    if (log.cancelled != std::vector {requests.at(41).id(), requests.at(3).id()}
        || requests.at(3).complete(7) || session->active_count() != 0
        || !last->result() || !*last->result() || !std::holds_alternative<HostCancelled>(**last->result())) {
        return failed("close must drain each remaining provider exactly once after restore");
    }
    return 0;
}

} // namespace

auto main() -> int {
    if (const auto result = subscription_lifetime()) return result;
    auto assertion_output = std::string {};
    const auto captured = HostOutput {
        .context = &assertion_output,
        .write = [](void* state, bool, std::string_view bytes) noexcept {
            static_cast<std::string*>(state)->append(bytes);
        }
    };
    const auto assertion = HostProgram::load("assert_context", R"cv(const "outer" { print("before");
    const "inner" { assert(false, "broken"); }
})cv", captured);
    if (assertion
        || assertion.error().kind != HostErrorKind::Analysis
        || assertion.error().message != "broken\nwhile evaluating this const block \"inner\""
        || !assertion.error().location
        || assertion.error().location->file != "assert_context.cv"
        || assertion.error().location->line != 2
        || assertion.error().location->column != 21
        || assertion_output != "before") {
        return failed("static assertion must keep its message, source, output, and nearest block");
    }

    if (const auto result = static_lengths(captured, assertion_output)) return result;
    if (scheduling() != 0 || compiled_entries() != 0 || opaque_copy_take() != 0) {
        return 1;
    }

    constexpr auto cancellation_source = R"cv(
import std::async using { cancel, cancel_point }
async fn check_cancel() { await cancel_point(); }
async fn propagate() { async let child = check_cancel(); cancel(child); await child; }
)cv";
    auto session = HostSession::load("cancellation", cancellation_source, host_session_options());
    if (!session) {
        return failed(session.error().message);
    }
    auto cancelled = session->submit("propagate", {});
    if (!cancelled) {
        return failed(cancelled.error().message);
    }
    if (pump(*session) != HostSessionStatus::Idle) {
        return failed("cancelled source did not settle");
    }
    const auto* completion = cancelled->result();
    if (!completion || !*completion || !std::holds_alternative<HostCancelled>(**completion)) {
        return failed("observing a cancelled source child must cancel the host invocation");
    }

    constexpr auto source = R"cv(
struct Rejected { code: i32 }
enum Payload { Empty, Bytes(String, Vector<u8>) }
struct Packet { body: Payload, values: Vector<i32> }

fn echo(value: Packet) -> Packet => value;

fn answer(value: i32) -> i32 throw Rejected {
    if value < 0 => throw Rejected { code: value };
    return value + 1;
}
)cv";
    auto program = HostProgram::load("hosting_test", source);
    if (!program) {
        return failed(program.error().message);
    }
    const auto function = program->function("answer");
    if (!function) {
        return failed(function.error().message);
    }

    const auto arguments = std::array {HostValue {std::int32_t {41}}};
    for (auto attempt = 0; attempt < 2; ++attempt) {
        const auto result = function->call(arguments, host_call_options());
        if (!result) {
            return failed(result.error().message);
        }
        const auto* value = std::get_if<HostValue>(&*result);
        const auto* integer = value ? std::get_if<std::int32_t>(value) : nullptr;
        if (!integer || *integer != 42) {
            return failed("repeated source calls must return 42");
        }
    }

    const auto rejected = std::array {HostValue {std::int32_t {-7}}};
    const auto result = function->call(rejected, host_call_options());
    if (!result) {
        return failed(result.error().message);
    }
    const auto* failure = std::get_if<HostFailure>(&*result);
    if (!failure || failure->module_path() != "hosting_test" || failure->name() != "Rejected") {
        return failed("source failure must preserve its nominal type");
    }
    const auto* record = std::get_if<HostRecord>(&failure->payload());
    const auto* field = record ? record->field("code") : nullptr;
    const auto* code = field ? std::get_if<std::int32_t>(field) : nullptr;
    if (!code || *code != -7) {
        return failed("source failure must preserve its payload");
    }

    const auto echo = program->function("echo");
    if (!echo) {
        return failed(echo.error().message);
    }
    auto bytes = carven::runtime::Vector<std::uint8_t>();
    bytes.push(0);
    bytes.push(127);
    bytes.push(255);
    const auto packet = HostRecord {
        "hosting_test",
        "Packet",
        {{"body", HostEnum {"hosting_test", "Payload", "Bytes", {std::string("data"), bytes}}},
         {"values", std::vector<HostValue> {std::int32_t(4), std::int32_t(-2)}}}
    };
    const auto packet_arguments = std::array {HostValue {packet}};
    const auto echoed = echo->call(packet_arguments, host_call_options());
    if (!echoed) {
        return failed(echoed.error().message);
    }
    const auto* returned = std::get_if<HostValue>(&*echoed);
    const auto* output = returned ? std::get_if<HostRecord>(returned) : nullptr;
    const auto* body = output ? output->field("body") : nullptr;
    const auto* payload = body ? std::get_if<HostEnum>(body) : nullptr;
    if (!output
        || output->module_path != "hosting_test"
        || output->name != "Packet"
        || !payload
        || payload->module_path != "hosting_test"
        || payload->name != "Payload"
        || payload->case_name != "Bytes"
        || payload->payload.size() != 2) {
        return failed("nested values must preserve their source types and enum case");
    }
    const auto* label = std::get_if<std::string>(&payload->payload[0]);
    const auto* copied = std::get_if<carven::runtime::Vector<std::uint8_t>>(&payload->payload[1]);
    if (!label
        || *label != "data"
        || !copied
        || copied->size() != 3
        || copied->begin()[0] != 0
        || copied->begin()[1] != 127
        || copied->begin()[2] != 255) {
        return failed("nested text and bytes must survive a source round trip");
    }
    const auto* values = output->field("values");
    const auto* sequence = values ? std::get_if<std::vector<HostValue>>(values) : nullptr;
    if (!sequence || sequence->size() != 2) {
        return failed("nested sequences must preserve their shape");
    }
    const auto* first = std::get_if<std::int32_t>(&(*sequence)[0]);
    const auto* second = std::get_if<std::int32_t>(&(*sequence)[1]);
    if (!first || *first != 4 || !second || *second != -2) {
        return failed("nested sequences must preserve their values");
    }
    std::cout << "hosting: passed\n";
}
