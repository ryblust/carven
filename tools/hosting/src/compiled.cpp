#include "compiled.hpp"

#include <carven/runtime/execution/execution.hpp>

HostEntry::HostEntry(State state) noexcept : state(std::move(state)) {}

auto HostEntryAccess::registration(const HostEntry& entry) noexcept -> const HostEntry::State& {
    return entry.state;
}

namespace carven::hosting::detail {

CompiledServices::CompiledServices(
    std::span<const HostServiceBinding> services,
    bool allow_effects
) noexcept
{
    for (const auto& service : services) {
        const auto& binding = HostServiceAccess::registration(service);
        if (binding.native.target != nullptr
            && (allow_effects || binding.static_effects != HostServiceEffects::Environment)) {
            providers.push_back(service);
            native.push_back(binding.native);
        }
    }
}

namespace {

class CompiledCall final : public HostCall {
public:
    CompiledCall(HostLimits limits, std::shared_ptr<const CompiledServices> services) noexcept
        : services(std::move(services)),
          environment {limits, this->services->providers, this->services->native, &driver},
          context(HostContextAccess::make(environment)) {}

    auto prepare(const HostEntry& entry, std::span<const HostValue> values) noexcept
        -> std::expected<void, HostError> {
        const auto& registration = HostEntryAccess::registration(entry);
        auto decoded = registration.prepare(values, registration.contract, context);
        if (!decoded) return std::unexpected(std::move(decoded.error()));
        call = std::move(*decoded);
        return {};
    }

    auto advance() noexcept -> HostTaskStatus override {
        if (cancelled && !started) return HostTaskStatus::Finished;
        started = true;
        const auto scope = HostContextAccess::native_scope(context);
        const auto progress = call->advance();
        if (progress != HostTaskStatus::Finished && HostContextAccess::stopped_error(context)) {
            cancel();
            return HostTaskStatus::Runnable;
        }
        return progress;
    }

    auto wait(std::optional<std::int64_t> deadline) noexcept -> bool override {
        const auto scope = HostContextAccess::native_scope(context);
        return call->wait(deadline);
    }

    auto cancel() noexcept -> void override {
        if (cancelled) return;
        cancelled = true;
        HostContextAccess::cancel(context);
        if (started) call->cancel();
    }

    auto take_result() noexcept -> std::expected<HostOutcome, HostError> override {
        const auto scope = HostContextAccess::native_scope(context);
        if (const auto* error = HostContextAccess::stopped_error(context)) {
            return std::unexpected(*error);
        }
        if (!started) return HostCancelled {};
        return call->take_result();
    }

private:
    std::shared_ptr<const CompiledServices> services;
    carven::runtime::execution::Driver driver;
    HostEnvironment environment;
    HostCallContext context;
    std::unique_ptr<HostCall> call;
    bool started = false;
    bool cancelled = false;
};

} // namespace

auto prepare_compiled_call(
    const HostEntry& entry,
    std::span<const HostValue> arguments,
    HostLimits limits,
    std::shared_ptr<const CompiledServices> services
) noexcept -> std::expected<std::unique_ptr<HostCall>, HostError> {
    auto call = std::make_unique<CompiledCall>(limits, std::move(services));
    auto prepared = call->prepare(entry, arguments);
    if (!prepared) return std::unexpected(std::move(prepared.error()));
    return call;
}

} // namespace carven::hosting::detail
