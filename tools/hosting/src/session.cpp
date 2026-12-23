#include "program.hpp"
#include "compiled.hpp"

#include <carven/runtime/text/utf8.hpp>

#include <algorithm>
#include <deque>
#include <mutex>

namespace native = carven::hosting::detail;

struct HostTaskState {
    HostTaskStatus status = HostTaskStatus::Runnable;
    bool cancelled = false;
    std::optional<std::expected<HostOutcome, HostError>> result;
};

namespace {

struct QueuedEvent {
    std::weak_ptr<HostEventState> subscription;
    std::vector<HostValue> arguments;
    std::shared_ptr<HostTaskState> task;
};

void finish(HostTaskState& task, std::expected<HostOutcome, HostError> result) noexcept {
    task.result.emplace(std::move(result));
    task.status = HostTaskStatus::Finished;
}

void cancel_event(const QueuedEvent& event) noexcept {
    finish(*event.task, HostOutcome(HostCancelled {}));
}

struct Mailbox {
    std::mutex mutex;
    std::deque<QueuedEvent> events;
    bool accepting = true;

    auto take() noexcept -> std::optional<QueuedEvent> {
        const auto lock = std::lock_guard(mutex);
        if (events.empty()) return std::nullopt;
        auto event = std::move(events.front());
        events.pop_front();
        return event;
    }

    auto size() noexcept -> std::size_t {
        const auto lock = std::lock_guard(mutex);
        return events.size();
    }

    void close() noexcept {
        auto revoked = std::deque<QueuedEvent>();
        {
            const auto lock = std::lock_guard(mutex);
            accepting = false;
            revoked.swap(events);
        }
        for (const auto& event : revoked) cancel_event(event);
    }
};

} // namespace

struct HostEventState {
    std::weak_ptr<Mailbox> mailbox;
    HostObjectRef owner;
    std::string name;
    // Posting reads active under the mailbox lock. Lifecycle writes are serialized.
    bool active = true;
};

namespace {

void revoke(const std::shared_ptr<HostEventState>& subscription) noexcept {
    const auto queue = subscription->mailbox.lock();
    if (!queue) return;
    auto revoked = std::vector<QueuedEvent>();
    {
        const auto lock = std::lock_guard(queue->mutex);
        if (!subscription->active) return;
        subscription->active = false;
        auto current = queue->events.begin();
        while (current != queue->events.end()) {
            const auto& owner = current->subscription;
            if (!owner.owner_before(subscription) && !subscription.owner_before(owner)) {
                revoked.push_back(std::move(*current));
                current = queue->events.erase(current);
            } else {
                ++current;
            }
        }
    }
    for (const auto& event : revoked) cancel_event(event);
}

struct Invocation {
    std::unique_ptr<HostCall> call;
    std::shared_ptr<HostTaskState> task;

    void advance() noexcept {
        if (task->cancelled) call->cancel();
        task->status = call->advance();
        if (task->status == HostTaskStatus::Finished) task->result.emplace(call->take_result());
    }
};

class Dispatch final {
public:
    explicit Dispatch(bool& flag) noexcept : active(flag) { active = true; }
    ~Dispatch() noexcept { active = false; }
    Dispatch(const Dispatch&) = delete;
    auto operator=(const Dispatch&) -> Dispatch& = delete;

private:
    bool& active;
};

auto unavailable() noexcept -> std::unexpected<HostError> {
    return std::unexpected(hosting_error(HostErrorKind::Input, "session is closed or dispatching"));
}

auto supported(HostSessionOptions options) noexcept -> bool {
    return options.objects.empty() && native::supported(options.calls);
}

auto unsupported() noexcept -> std::unexpected<HostError> {
    return std::unexpected(hosting_error(HostErrorKind::Signature, "unsupported hosting session policy"));
}

auto entry_name(const HostEntry& entry) noexcept -> std::string_view {
    return HostEntryAccess::registration(entry).contract.name;
}

} // namespace

struct HostCodeState {
    std::weak_ptr<Mailbox> owner;
    std::shared_ptr<const HostProgramState> latest;
    // Indexed by the session's fixed registration order. Null selects compiled code.
    std::vector<std::shared_ptr<const HostFunctionState>> replacements;
};

HostCodeSnapshot::HostCodeSnapshot(std::shared_ptr<const HostCodeState> code) noexcept
    : code(std::move(code)) {}

struct HostSessionState {
    HostSessionState(
        std::string_view module,
        HostSessionOptions options,
        native::Catalog catalog
    ) noexcept
        : module(module), calls(options.calls), catalog(std::move(catalog)),
          services(std::make_shared<native::CompiledServices>(
              options.services, options.calls.allow_host_effects
          )) {}

    std::string module;
    std::shared_ptr<const HostCodeState> code;
    HostCallOptions calls;
    native::Catalog catalog;
    std::shared_ptr<const native::CompiledServices> services;
    std::vector<HostEntry> entries;
    std::deque<Invocation> pending;
    std::shared_ptr<Mailbox> mailbox = std::make_shared<Mailbox>();
    bool prefer_event = true;
    bool dispatching = false;
    bool closed = false;
};

namespace {

auto enqueue(
    HostSessionState& state,
    std::shared_ptr<const HostFunctionState> function,
    std::span<const HostValue> arguments,
    const std::shared_ptr<HostTaskState>& task
) noexcept -> std::expected<void, HostError> {
    auto call = native::prepare_call(std::move(function), arguments, state.calls, state.catalog);
    if (!call) return std::unexpected(std::move(call.error()));
    state.pending.push_back({std::move(*call), task});
    return {};
}

} // namespace

HostEvent::HostEvent(std::weak_ptr<HostEventState> state) noexcept
    : state(std::move(state)) {}

auto HostEvent::post(std::span<const HostValue> arguments) const noexcept -> std::optional<HostTask> {
    const auto subscription = state.lock();
    if (!subscription) return std::nullopt;
    const auto queue = subscription->mailbox.lock();
    if (!queue) return std::nullopt;
    const auto accepts = [&]() noexcept {
        return queue->accepting && subscription->active && queue->events.size() < 256;
    };
    {
        const auto lock = std::lock_guard(queue->mutex);
        if (!accepts()) return std::nullopt;
    }
    auto task = std::make_shared<HostTaskState>();
    auto event = QueuedEvent {subscription, {arguments.begin(), arguments.end()}, task};
    {
        const auto lock = std::lock_guard(queue->mutex);
        if (!accepts()) return std::nullopt;
        queue->events.push_back(std::move(event));
    }
    return HostTask(std::move(task));
}

HostSubscription::HostSubscription(std::shared_ptr<HostEventState> state) noexcept
    : state(std::move(state)) {}

HostSubscription::HostSubscription(HostSubscription&&) noexcept = default;

HostSubscription::~HostSubscription() noexcept { cancel(); }

auto HostSubscription::event() const noexcept -> HostEvent { return HostEvent(state); }

auto HostSubscription::cancel() noexcept -> void {
    if (state) revoke(std::exchange(state, {}));
}

auto host_session_options() noexcept -> HostSessionOptions {
    return {.calls = host_call_options(), .objects = {}, .entries = {}, .services = {}};
}

HostSession::HostSession(std::unique_ptr<HostSessionState> state) noexcept
    : state(std::move(state)) {}

HostSession::HostSession(HostSession&&) noexcept = default;

HostSession::~HostSession() noexcept { close(); }

auto HostSession::create(const HostProgram& program, HostSessionOptions options) noexcept
    -> std::expected<HostSession, HostError> {
    if (!program.state) return unavailable();
    auto session = create(program.state->module, options);
    if (!session) return session;
    auto admitted = native::validate_providers(*program.state, session->state->catalog);
    if (!admitted) return std::unexpected(std::move(admitted.error()));
    auto published = session->publish(program.state, {});
    if (!published) return std::unexpected(std::move(published.error()));
    return session;
}

auto HostSession::create(std::string_view module, HostSessionOptions options) noexcept
    -> std::expected<HostSession, HostError> {
    if (!supported(options)) return unsupported();
    auto valid_module = native::validate_module(module);
    if (!valid_module) return std::unexpected(std::move(valid_module.error()));
    auto catalog = native::make_catalog(options);
    if (!catalog) return std::unexpected(std::move(catalog.error()));
    auto state = std::make_unique<HostSessionState>(module, options, std::move(*catalog));
    for (const auto& entry : options.entries) {
        const auto& registration = HostEntryAccess::registration(entry);
        const auto& contract = registration.contract;
        if (contract.name.empty() || !carven::runtime::utf8_is_valid(contract.name)
            || !registration.prepare || !contract.result.describe
            || std::ranges::any_of(contract.parameters, [](const auto& parameter) noexcept {
                return parameter.access == HostCallAccess::Write || !parameter.type.describe;
            })) {
            return std::unexpected(hosting_error(HostErrorKind::Signature, "invalid compiled entry"));
        }
        if (std::ranges::find(state->entries, contract.name, entry_name)
            != state->entries.end()) {
            return std::unexpected(hosting_error(
                HostErrorKind::Arguments, "duplicate compiled entry: " + contract.name
            ));
        }
        state->entries.push_back(entry);
    }
    auto initial = std::make_shared<HostCodeState>();
    initial->owner = state->mailbox;
    initial->replacements.resize(state->entries.size());
    state->code = std::move(initial);
    return HostSession(std::move(state));
}

auto HostSession::load(
    std::string_view module,
    std::string_view text,
    HostSessionOptions options
) noexcept -> std::expected<HostSession, HostError> {
    const auto source = HostSource {std::string(module), std::string(module) + ".cv", std::string(text)};
    return load(module, std::span(&source, 1), options);
}

auto HostSession::load(
    std::string_view module,
    std::span<const HostSource> sources,
    HostSessionOptions options,
    HostSourceResolver dependencies
) noexcept -> std::expected<HostSession, HostError> {
    auto session = create(module, options);
    if (!session) return session;
    auto loaded = session->reload(sources, dependencies);
    if (!loaded) return std::unexpected(std::move(loaded.error()));
    return session;
}

auto HostSession::reload(
    std::string_view text,
    std::span<const std::string_view> required
) noexcept -> std::expected<void, HostError> {
    if (!state || state->closed || state->dispatching) return unavailable();
    const auto source = HostSource {
        state->module,
        state->module + ".cv",
        std::string(text)
    };
    return reload(std::span(&source, 1), {}, required);
}

auto HostSession::reload(
    std::span<const HostSource> sources,
    HostSourceResolver dependencies,
    std::span<const std::string_view> required
) noexcept -> std::expected<void, HostError> {
    if (!state || state->closed || state->dispatching) return unavailable();
    const auto dispatch = Dispatch(state->dispatching);
    auto program = native::load_program(
        state->module, sources, state->calls.output, dependencies, state->catalog
    );
    if (!program) return std::unexpected(std::move(program.error()));
    return publish(std::move(*program), required);
}

auto HostSession::publish(
    std::shared_ptr<const HostProgramState> program,
    std::span<const std::string_view> required
) noexcept -> std::expected<void, HostError> {
    const auto candidate = HostProgram(program);
    for (const auto name : required) {
        // Registered names are resolved with their signatures below.
        if (std::ranges::find(state->entries, name, entry_name) != state->entries.end()) continue;
        auto function = candidate.function(name);
        if (!function) return std::unexpected(std::move(function.error()));
    }
    // Inherit omitted bindings, without chaining snapshots or copying contracts.
    auto next = std::make_shared<HostCodeState>(*state->code);
    next->latest = std::move(program);
    for (std::size_t index = 0; index < state->entries.size(); ++index) {
        const auto& entry = state->entries[index];
        auto function = candidate.function(entry_name(entry));
        if (!function) {
            if (function.error().kind == HostErrorKind::Lookup
                && std::ranges::find(required, entry_name(entry)) == required.end()) continue;
            return std::unexpected(std::move(function.error()));
        }
        auto signature = native::replacement_signature(*function->state);
        if (!signature) return std::unexpected(std::move(signature.error()));
        const auto& expected = HostEntryAccess::registration(entry).contract.source_signature;
        if (!expected || expected->empty() || *signature != *expected) {
            return std::unexpected(hosting_error(
                HostErrorKind::Signature, "source replacement changes the compiled entry: "
                    + std::string(entry_name(entry))
            ));
        }
        next->replacements[index] = std::move(function->state);
    }
    state->code = std::move(next);
    return {};
}

auto HostSession::snapshot_code() const noexcept -> std::expected<HostCodeSnapshot, HostError> {
    if (!state || state->closed || state->dispatching) return unavailable();
    return HostCodeSnapshot(state->code);
}

auto HostSession::restore(const HostCodeSnapshot& snapshot) noexcept -> std::expected<void, HostError> {
    if (!state || state->closed || state->dispatching) return unavailable();
    if (!snapshot.code || snapshot.code->owner.lock() != state->mailbox) {
        return std::unexpected(hosting_error(
            HostErrorKind::Arguments, "code snapshot belongs to a different session"
        ));
    }
    state->code = snapshot.code;
    return {};
}

auto HostSession::diagnostics() const noexcept -> std::string_view {
    if (!state || !state->code || !state->code->latest) return {};
    return HostProgram(state->code->latest).diagnostics();
}

auto HostSession::submit(
    const HostFunction& function,
    std::span<const HostValue> arguments
) noexcept -> std::expected<HostTask, HostError> {
    if (!state || state->closed || state->dispatching) return unavailable();
    if (!function.state || function.state->owner != state->code->latest) {
        return std::unexpected(hosting_error(
            HostErrorKind::Arguments, "function does not belong to the session's latest program"
        ));
    }
    const auto dispatch = Dispatch(state->dispatching);
    auto task = std::make_shared<HostTaskState>();
    auto admitted = enqueue(*state, function.state, arguments, task);
    if (!admitted) return std::unexpected(std::move(admitted.error()));
    return HostTask(std::move(task));
}

auto HostSession::submit(
    std::string_view name,
    std::span<const HostValue> arguments
) noexcept -> std::expected<HostTask, HostError> {
    if (!state || state->closed || state->dispatching) return unavailable();
    const auto dispatch = Dispatch(state->dispatching);
    auto task = std::make_shared<HostTaskState>();
    auto admitted = enqueue_named(name, arguments, task);
    if (!admitted) return std::unexpected(std::move(admitted.error()));
    return HostTask(std::move(task));
}

auto HostSession::enqueue_named(
    std::string_view name,
    std::span<const HostValue> arguments,
    const std::shared_ptr<HostTaskState>& task
) noexcept -> std::expected<void, HostError> {
    const auto entry = std::ranges::find(state->entries, name, entry_name);
    if (entry != state->entries.end()) {
        const auto index = static_cast<std::size_t>(entry - state->entries.begin());
        const auto& replacement = state->code->replacements[index];
        if (replacement) return enqueue(*state, replacement, arguments, task);
        auto call = native::prepare_compiled_call(
            *entry, arguments, state->calls.limits, state->services
        );
        if (!call) return std::unexpected(std::move(call.error()));
        state->pending.push_back({std::move(*call), task});
        return {};
    }
    auto function = HostProgram(state->code->latest).function(name);
    if (!function) return std::unexpected(std::move(function.error()));
    return enqueue(*state, function->state, arguments, task);
}

auto HostSession::subscribe(HostObjectRef owner, std::string_view name) noexcept
    -> std::expected<HostSubscription, HostError> {
    if (!state || state->closed || state->dispatching) return unavailable();
    if (!owner.alive()) {
        return std::unexpected(hosting_error(HostErrorKind::Arguments, "event owner is no longer alive"));
    }
    if (std::ranges::find(state->entries, name, entry_name) == state->entries.end()) {
        auto function = HostProgram(state->code->latest).function(name);
        if (!function) return std::unexpected(std::move(function.error()));
    }
    auto subscription = std::make_shared<HostEventState>(HostEventState {
        state->mailbox, std::move(owner), std::string(name)
    });
    if (!carven::runtime::hosting::detail::ObjectAccess::observe(
            subscription->owner,
            subscription,
            [](const std::shared_ptr<void>& target) noexcept {
                revoke(std::static_pointer_cast<HostEventState>(target));
            })) {
        return std::unexpected(hosting_error(HostErrorKind::Arguments, "event owner is no longer alive"));
    }
    return HostSubscription(std::move(subscription));
}

auto HostSession::poll(std::size_t quantum) noexcept -> HostSessionStatus {
    if (!state || state->closed) return HostSessionStatus::Closed;
    if (state->dispatching) std::terminate();
    const auto dispatch = Dispatch(state->dispatching);
    auto waiting = 0uz;
    while (quantum != 0) {
        if (state->prefer_event || state->pending.empty()) {
            if (auto event = state->mailbox->take()) {
                --quantum;
                state->prefer_event = false;
                waiting = 0;
                const auto subscription = event->subscription.lock();
                if (!subscription || !subscription->active || !subscription->owner.alive()
                    || event->task->cancelled) {
                    cancel_event(*event);
                    continue;
                }
                auto admitted = enqueue_named(subscription->name, event->arguments, event->task);
                if (!admitted) finish(*event->task, std::unexpected(std::move(admitted.error())));
                continue;
            }
        }
        if (state->pending.empty()) break;
        --quantum;
        auto current = std::move(state->pending.front());
        state->pending.pop_front();
        current.advance();
        state->prefer_event = true;
        const auto status = current.task->status;
        waiting = status == HostTaskStatus::Waiting ? waiting + 1 : 0;
        if (status != HostTaskStatus::Finished) state->pending.push_back(std::move(current));
        if (waiting == state->pending.size() && state->mailbox->size() == 0) break;
    }
    if (state->mailbox->size() != 0) return HostSessionStatus::Runnable;
    if (state->pending.empty()) return HostSessionStatus::Idle;
    return std::ranges::any_of(state->pending, [](const Invocation& invocation) noexcept {
        return invocation.task->status == HostTaskStatus::Runnable;
    }) ? HostSessionStatus::Runnable : HostSessionStatus::Waiting;
}

auto HostSession::active_count() const noexcept -> std::size_t {
    return state ? state->pending.size() + state->mailbox->size() : 0;
}

auto HostSession::close() noexcept -> void {
    if (!state) return;
    if (state->dispatching) std::terminate();
    if (state->closed) return;
    const auto dispatch = Dispatch(state->dispatching);
    state->closed = true;
    state->mailbox->close();
    for (auto& current : state->pending) current.task->cancelled = true;
    auto waiting = 0uz;
    while (!state->pending.empty()) {
        auto current = std::move(state->pending.front());
        state->pending.pop_front();
        current.advance();
        const auto status = current.task->status;
        waiting = status == HostTaskStatus::Waiting ? waiting + 1 : 0;
        if (status != HostTaskStatus::Finished) state->pending.push_back(std::move(current));
        if (waiting != 0 && waiting == state->pending.size()) {
            // Independent native roots need a bounded wait so every owner is polled again.
            const auto deadline = carven::evaluation::native::monotonic() + 10'000'000;
            const auto owned = std::ranges::any_of(state->pending, [deadline](Invocation& pending) noexcept {
                return pending.call->wait(deadline);
            });
            if (!owned) std::terminate();
            waiting = 0;
        }
    }
    state->code.reset();
    state->services.reset();
    state->entries.clear();
    state->catalog = {};
}

HostTask::HostTask(std::shared_ptr<HostTaskState> state) noexcept : state(std::move(state)) {}

auto HostTask::status() const noexcept -> HostTaskStatus {
    return state ? state->status : HostTaskStatus::Finished;
}

auto HostTask::cancel() const noexcept -> void {
    if (state && !state->result) {
        state->cancelled = true;
        state->status = HostTaskStatus::Runnable;
    }
}

auto HostTask::result() const noexcept -> const std::expected<HostOutcome, HostError>* {
    return state && state->result ? &*state->result : nullptr;
}
