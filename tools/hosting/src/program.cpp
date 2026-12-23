#include "program.hpp"
#include "resolver.hpp"
#include "value.hpp"

#include <carven/api/tools/hosting/src/entry.hpp>
#include <carven/runtime/hosting/enumeration.hpp>
#include <carven/runtime/text/utf8.hpp>

#include <algorithm>
#include <limits>

namespace source = carven::api::tools::hosting::src::entry;
namespace native = carven::hosting::detail;
using carven::runtime::String;

namespace {

using carven::api::evaluation::value::tape::ValueBudget;
using native::Atoms;
using native::field;
using source::Arguments;
using source::Batch;
using source::SourceInput;

auto handle(const void* pointer) noexcept -> std::size_t {
    static_assert(sizeof(std::size_t) >= sizeof(std::uintptr_t));
    return reinterpret_cast<std::uintptr_t>(pointer);
}

template<class Result, class Fault>
auto outcome(carven::runtime::Outcome<Result, Fault> value) noexcept
    -> std::expected<Result, HostError> {
    if (auto* success = value.success_if()) {
        if constexpr (std::is_void_v<Result>) {
            return {};
        } else {
            return std::move(success->value);
        }
    }
    if (const auto* fault = value.template failure_if<Fault>()) {
        auto failure = hosting_error(
            static_cast<HostErrorKind>(field<"category">(*fault)),
            std::string(field<"message">(*fault).as_str())
        );
        const auto& path = field<"file">(*fault);
        if (!path.as_str().empty()) {
            failure.location = HostLocation {
                std::string(path.as_str()),
                field<"line">(*fault),
                field<"column">(*fault)
            };
        }
        return std::unexpected(std::move(failure));
    }
    return std::unexpected(hosting_error(HostErrorKind::Execution, "source execution stopped"));
}

template<class Result>
auto outcome(carven::runtime::Outcome<Result> value) noexcept -> std::expected<Result, HostError> {
    if (auto* success = value.success_if()) {
        return std::move(success->value);
    }
    return std::unexpected(hosting_error(HostErrorKind::Execution, "source execution stopped"));
}

template<class Report>
auto hosted_outcome(Report&& report) noexcept -> std::expected<HostOutcome, HostError> {
    auto converted = std::optional<HostOutcome>();
    const auto visited = carven::runtime::hosting::detail::visit_native_enum(
        std::forward<Report>(report),
        [&](std::string_view name, auto&& payload) {
            if constexpr (std::tuple_size_v<std::remove_cvref_t<decltype(payload)>> == 0) {
                if (name == "Cancelled") {
                    converted.emplace(std::in_place_type<HostCancelled>);
                }
            } else {
                auto value = native::value_result(std::move(std::get<0>(payload)));
                if (!value) {
                    return;
                }
                if (name == "Returned") {
                    converted.emplace(std::in_place_type<HostValue>, std::move(*value));
                } else if (name == "Raised") {
                    if (auto* record = std::get_if<HostRecord>(&*value)) {
                        converted.emplace(std::in_place_type<HostFailure>, std::move(*record));
                    } else if (auto* enumeration = std::get_if<HostEnum>(&*value)) {
                        converted.emplace(std::in_place_type<HostFailure>, std::move(*enumeration));
                    }
                }
            }
        }
    );
    if (!visited || !converted) {
        return std::unexpected(
            hosting_error(HostErrorKind::Execution, "unknown source completion")
        );
    }
    return std::move(*converted);
}

} // namespace

auto hosting_error(HostErrorKind kind, std::string message) noexcept -> HostError {
    return {.kind = kind, .message = std::move(message), .location = std::nullopt, .calls = {}};
}

HostValue::HostValue(HostObjectRef reference) noexcept
    : variant(std::in_place_type<HostObjectRef>, std::move(reference)) {}

HostValue::HostValue(const HostValue& other) noexcept
    : variant(static_cast<const variant&>(other)) {
    if (auto* native = std::get_if<HostObjectRef>(this)) {
        *native = carven::runtime::hosting::detail::ObjectAccess::copy_value(*native);
    }
}

auto HostValue::operator=(const HostValue& other) noexcept -> HostValue& {
    if (this != std::addressof(other)) {
        *this = HostValue(other);
    }
    return *this;
}

auto HostRecord::field(std::string_view name) const noexcept -> const HostValue* {
    for (const auto& field : fields) {
        if (field.name == name) {
            return &field.value;
        }
    }
    return nullptr;
}

HostFailure::HostFailure(HostRecord payload) noexcept
    : value(std::move(payload)) {}

HostFailure::HostFailure(HostEnum payload) noexcept
    : value(std::move(payload)) {}

auto HostFailure::module_path() const noexcept -> std::string_view {
    if (const auto* record = std::get_if<HostRecord>(&value)) {
        return record->module_path;
    }
    return std::get<HostEnum>(value).module_path;
}

auto HostFailure::name() const noexcept -> std::string_view {
    if (const auto* record = std::get_if<HostRecord>(&value)) {
        return record->name;
    }
    return std::get<HostEnum>(value).name;
}

auto HostFailure::payload() const& noexcept -> const HostValue& {
    return value;
}

auto HostFailure::payload() && noexcept -> HostValue {
    return std::move(value);
}

auto HostFailure::same_type(const HostFailure& other) const noexcept -> bool {
    return !name().empty() && module_path() == other.module_path() && name() == other.name();
}

HostProgram::HostProgram(std::shared_ptr<const HostProgramState> state) noexcept
    : state(std::move(state)) {}

HostFunction::HostFunction(std::shared_ptr<const HostFunctionState> state) noexcept
    : state(std::move(state)) {}

auto HostProgram::load(std::string_view module, std::string_view text, HostOutput output) noexcept
    -> std::expected<HostProgram, HostError> {
    const auto input = HostSource {
        .module_path = std::string(module),
        .origin = std::string(module) + ".cv",
        .text = std::string(text)
    };
    return load(module, std::span(&input, 1), output);
}

auto HostProgram::load(
    std::string_view module,
    std::span<const HostSource> inputs,
    HostOutput output,
    HostSourceResolver dependencies
) noexcept -> std::expected<HostProgram, HostError> {
    auto state = native::load_program(module, inputs, output, dependencies, {});
    if (!state) {
        return std::unexpected(std::move(state.error()));
    }
    return HostProgram(std::move(*state));
}

auto native::load_program(
    std::string_view module,
    std::span<const HostSource> inputs,
    HostOutput output,
    HostSourceResolver dependencies,
    const Catalog& catalog
) noexcept -> std::expected<std::shared_ptr<const HostProgramState>, HostError> {
    if (!carven::runtime::utf8_is_valid(module)) {
        return std::unexpected(hosting_error(HostErrorKind::Input, "invalid UTF-8 module name"));
    }
    auto sources = carven::runtime::Vector<SourceInput>();
    sources.reserve(inputs.size());
    for (const auto& input : inputs) {
        if (input.text.size() > native::source_byte_limit) {
            return std::unexpected(hosting_error(HostErrorKind::Input, native::source_limit_message));
        }
        if (!native::valid_source(input)) {
            return std::unexpected(hosting_error(HostErrorKind::Input, "invalid UTF-8 source"));
        }
        sources.push(native::source_value<SourceInput>(input));
    }

    auto resolver = native::Resolver {dependencies, std::nullopt};
    auto batch = Batch {};
    field<"sources">(batch) = std::move(sources);
    field<"resolver">(batch) = handle(&resolver);
    auto state = std::make_shared<HostProgramState>();
    state->module = std::string(module);
    const auto sink = native::Sink {output.context, output.write};
    auto loaded = outcome(
        source::load(
            handle(&state->program),
            handle(&sink),
            String::from_str(module),
            batch,
            catalog
        )
    );
    if (resolver.failure) {
        return std::unexpected(std::move(*resolver.failure));
    }
    if (!loaded) {
        return std::unexpected(std::move(loaded.error()));
    }
    return state;
}

auto native::validate_providers(const HostProgramState& program, const Catalog& catalog) noexcept
    -> std::expected<void, HostError> {
    return outcome(source::validate_providers(handle(&program.program), catalog));
}

auto native::validate_module(std::string_view module) noexcept -> std::expected<void, HostError> {
    if (!carven::runtime::utf8_is_valid(module)) {
        return std::unexpected(hosting_error(HostErrorKind::Input, "invalid UTF-8 module name"));
    }
    return outcome(source::validate_module(String::from_str(module)));
}

auto native::replacement_signature(const HostFunctionState& function) noexcept
    -> std::expected<std::string, HostError> {
    auto selected = outcome(source::replacement_signature(
        handle(&function.owner->program), function.index
    ));
    if (!selected) return std::unexpected(std::move(selected.error()));
    return std::string(selected->as_str());
}

auto HostProgram::diagnostics() const noexcept -> std::string_view {
    return {};
}

auto HostProgram::function(std::string_view name) const noexcept
    -> std::expected<HostFunction, HostError> {
    if (!state || !carven::runtime::utf8_is_valid(name)) {
        return std::unexpected(
            hosting_error(HostErrorKind::Lookup, "invalid program or function name")
        );
    }
    auto selected = outcome(source::select(handle(&state->program), String::from_str(name)));
    if (!selected) {
        return std::unexpected(std::move(selected.error()));
    }
    return HostFunction(
        std::make_shared<HostFunctionState>(HostFunctionState {
            state,
            field<"index">(*selected),
            field<"arity">(*selected),
            field<"asynchronous">(*selected)
        })
    );
}

auto host_call_options() noexcept -> HostCallOptions {
    constexpr auto unlimited = std::numeric_limits<std::size_t>::max();
    return {
        .output = {},
        .allow_host_effects = false,
        .limits = {unlimited, unlimited, unlimited, unlimited, unlimited, 64, 128},
        .native_types = {}
    };
}

namespace carven::hosting::detail {

auto supported(HostCallOptions options) noexcept -> bool {
    const auto defaults = host_call_options().limits;
    const auto& limits = options.limits;
    return limits.call_depth == defaults.call_depth;
}

namespace {

static_assert(static_cast<std::uint8_t>(HostTaskStatus::Runnable) == 0);
static_assert(static_cast<std::uint8_t>(HostTaskStatus::Waiting) == 1);
static_assert(static_cast<std::uint8_t>(HostTaskStatus::Finished) == 2);

class SourceCall final : public HostCall {
public:
    SourceCall(std::shared_ptr<const HostFunctionState> function, HostCallOptions options) noexcept
        : function(std::move(function)),
          sink {options.output.context, options.output.write},
          budget {},
          effects(options.allow_host_effects) {
        field<"remaining">(budget) = options.limits.byte_work;
        field<"per_value">(budget) = options.limits.value_bytes;
        field<"depth">(budget) = options.limits.value_depth;
        field<"elements">(budget) =
            std::min(options.limits.aggregate_work, options.limits.value_elements);
    }

    auto start(const Arguments& arguments, std::size_t steps, const Catalog& catalog) noexcept
        -> std::expected<void, HostError> {
        return outcome(
            source::begin(
                handle(&function->owner->program),
                handle(&activation),
                handle(&sink),
                function->index,
                arguments,
                steps,
                catalog,
                effects
            )
        );
    }

    auto advance() noexcept -> HostTaskStatus override {
        if (result) {
            return HostTaskStatus::Finished;
        }
        constexpr auto continuations = std::size_t(256);
        if (cancelled) {
            auto drained = outcome(carven::runtime::Outcome<std::uint8_t>::invoke([&] {
                return source::drain(handle(&activation), handle(&sink), continuations);
            }));
            if (!drained) {
                activation.value.reset();
                result.emplace(std::unexpected(std::move(drained.error())));
                return HostTaskStatus::Finished;
            }
            const auto status = static_cast<HostTaskStatus>(*drained);
            if (status == HostTaskStatus::Finished) {
                result.emplace(HostCancelled {});
            }
            return status;
        }
        auto status = outcome(
            source::poll(handle(&function->owner->program), handle(&activation), continuations)
        );
        if (!status) {
            activation.value.reset();
            result.emplace(std::unexpected(std::move(status.error())));
            return HostTaskStatus::Finished;
        }
        const auto progress = static_cast<HostTaskStatus>(*status);
        if (progress != HostTaskStatus::Finished) {
            return progress;
        }
        auto completed = outcome(
            source::finish(
                handle(&function->owner->program),
                handle(&activation),
                handle(&sink),
                function->index,
                budget
            )
        );
        if (!completed) {
            result.emplace(std::unexpected(std::move(completed.error())));
        } else {
            result.emplace(hosted_outcome(std::move(*completed)));
        }
        return HostTaskStatus::Finished;
    }

    auto wait(std::optional<std::int64_t> deadline) noexcept -> bool override {
        auto ready = outcome(carven::runtime::Outcome<bool>::invoke([&] {
            return source::wait(handle(&activation), deadline.has_value(), deadline.value_or(0));
        }));
        if (!ready) {
            activation.value.reset();
            result.emplace(std::unexpected(std::move(ready.error())));
            return true;
        }
        return *ready;
    }

    auto cancel() noexcept -> void override { cancelled = true; }

    auto take_result() noexcept -> std::expected<HostOutcome, HostError> override {
        return std::move(*result);
    }

private:
    std::shared_ptr<const HostFunctionState> function;
    Sink sink;
    ValueBudget budget;
    bool effects;
    CallSlot activation;
    std::optional<std::expected<HostOutcome, HostError>> result;
    bool cancelled = false;
};

} // namespace

auto prepare_call(
    std::shared_ptr<const HostFunctionState> function,
    std::span<const HostValue> arguments,
    HostCallOptions options,
    const Catalog& catalog
) noexcept -> std::expected<std::unique_ptr<HostCall>, HostError> {
    if (!function) {
        return std::unexpected(
            hosting_error(HostErrorKind::Lookup, "function handle was moved from")
        );
    }
    if (!supported(options)) {
        return std::unexpected(
            hosting_error(HostErrorKind::Signature, "unsupported hosting call policy")
        );
    }
    if (arguments.size() != function->arity) {
        return std::unexpected(hosting_error(
            HostErrorKind::Arguments,
            "hosted argument count does not match the function"
        ));
    }
    auto budget = options.limits;
    auto values = Atoms();
    values.reserve(arguments.size());
    for (const auto& argument : arguments) {
        auto appended = native::append_argument(argument, budget, values);
        if (!appended) {
            return std::unexpected(std::move(appended.error()));
        }
    }
    auto call = std::make_unique<SourceCall>(std::move(function), options);
    auto input = Arguments {};
    field<"values">(input) = std::move(values);
    field<"count">(input) = arguments.size();
    auto started = call->start(input, options.limits.steps, catalog);
    if (!started) {
        return std::unexpected(std::move(started.error()));
    }
    return call;
}

} // namespace carven::hosting::detail

auto HostFunction::call(
    std::span<const HostValue> arguments,
    HostCallOptions options
) const noexcept -> std::expected<HostOutcome, HostError> {
    if (state && state->asynchronous) {
        return std::unexpected(
            hosting_error(HostErrorKind::Signature, "async functions require a hosting session")
        );
    }
    auto catalog = native::make_catalog(HostSessionOptions {
        .calls = options,
        .objects = {},
        .entries = {},
        .services = {}
    });
    if (!catalog) {
        return std::unexpected(std::move(catalog.error()));
    }
    auto call = native::prepare_call(state, arguments, options, *catalog);
    if (!call) {
        return std::unexpected(std::move(call.error()));
    }
    while (true) {
        const auto progress = (*call)->advance();
        if (progress == HostTaskStatus::Finished) {
            break;
        }
        if (progress == HostTaskStatus::Waiting && !(*call)->wait(std::nullopt)) {
            std::terminate();
        }
    }
    return (*call)->take_result();
}
