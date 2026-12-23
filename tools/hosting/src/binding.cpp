#include "binding.hpp"
#include "context.hpp"
#include "provider_value.hpp"

#include "../../../src/evaluation/native/binding.hpp"

#include <carven/hosting/value.hpp>
#include <carven/runtime/text/utf8.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <exception>

HostServiceBinding::HostServiceBinding(State state) noexcept
    : state(std::move(state)) {}

auto HostServiceBinding::with_static_execution(HostServiceEffects effects) && noexcept
    -> HostServiceBinding {
    state.static_effects = effects;
    return std::move(*this);
}

auto HostServiceAccess::make(HostServiceBinding::State state) noexcept -> HostServiceBinding {
    return HostServiceBinding(std::move(state));
}

auto HostServiceAccess::registration(const HostServiceBinding& binding) noexcept
    -> const HostServiceBinding::State& {
    return binding.state;
}

auto hosting_valid_text(std::string_view text) noexcept -> bool {
    return carven::runtime::utf8_is_valid(text);
}

namespace {

namespace evaluator = carven::evaluation::native;

struct ScalarBinding final {
    HostTypedCall call;
    void* context;
    HostLimits limits;
};

auto signed_32(HostCallType type) noexcept -> bool {
    if (type.describe == nullptr) {
        return false;
    }
    const auto& shape = type.describe();
    return shape.kind == HostTypeKind::Integer
        && shape.integer_bits == 32
        && shape.integer_signed
        && shape.native_type == host_object_type<std::int32_t>();
}

auto cpp_scalar(const HostCallContract& contract) noexcept -> bool {
    return contract.cpp_operation == HostCppOperationKind::Function
        && contract.execution == HostCallExecution::Synchronous
        && contract.parameters.size() == 1
        && contract.parameters[0].access == HostCallAccess::Read
        && signed_32(contract.parameters[0].type)
        && signed_32(contract.result)
        && contract.failures.empty()
        && contract.native_types.empty()
        && !contract.source_signature;
}

using String = carven::runtime::String;
using Bytes = carven::runtime::Vector<std::uint8_t>;
using OpaqueTypes = std::vector<std::shared_ptr<const evaluator::OpaqueType>>;

auto opaque_type(
    const OpaqueTypes& types,
    std::string_view signature,
    const HostType& type
) noexcept -> std::shared_ptr<const evaluator::OpaqueType> {
    if (!signature.starts_with("native{") || !signature.ends_with('}')) {
        return {};
    }
    const auto name = signature.substr(7, signature.size() - 8);
    const auto found = std::ranges::find_if(types, [&](const auto& candidate) noexcept {
        return candidate->name == name && candidate->identity == type.native_type;
    });
    return found == types.end() ? nullptr : *found;
}

// Generated signatures may contain C++ template commas inside a native leaf.
auto next_parameter(std::string_view& signature) noexcept -> std::string_view {
    auto depth = 0uz;
    for (auto index = 0uz; index < signature.size(); ++index) {
        const auto byte = signature[index];
        if (byte == '{') ++depth;
        if (byte == '}' && depth != 0) --depth;
        if (byte == ',' && depth == 0) {
            const auto head = signature.substr(0, index);
            signature.remove_prefix(index + 1);
            return head;
        }
    }
    return std::exchange(signature, {});
}

auto provider_type(HostCallType call_type, bool unit) noexcept -> evaluator::CarrierType {
    using evaluator::carrier_type;
    if (!call_type.describe || call_type.allow_cpp) {
        return {};
    }
    const auto& type = call_type.describe();
    switch (type.kind) {
        case HostTypeKind::Void:
            if (unit) {
                return carrier_type<void>();
            }
            break;
        case HostTypeKind::Boolean: return carrier_type<bool>();
        case HostTypeKind::Integer:
            if (type.integer_bits == 8
                || type.integer_bits == 16
                || type.integer_bits == 32
                || type.integer_bits == 64) {
                return {type.native_type, 1, type.integer_bits, type.integer_signed};
            }
            break;
        case HostTypeKind::String:
            if (type.native_type == host_object_type<String>()) {
                return carrier_type<String>();
            }
            break;
        case HostTypeKind::Vector:
            if (type.native_type == host_object_type<Bytes>()) {
                return carrier_type<Bytes>();
            }
            break;
        default: break;
    }
    return {};
}

auto construct_provider(
    std::shared_ptr<const void> context,
    const evaluator::Arguments& arguments
) noexcept -> evaluator::Pending;

auto provider_record(const HostType& type, std::string_view name) noexcept
    -> std::optional<evaluator::ResultTypes> {
    auto proof = evaluator::ResultTypes();
    if (type.kind != HostTypeKind::Record || type.name != name || type.fields.size() >= 4096) {
        return std::nullopt;
    }
    proof.add_source(evaluator::record_kind, 0, false, name, {}, type.fields.size());
    for (const auto& field : type.fields) {
        const auto shape = provider_type({.describe = field.describe, .allow_cpp = false}, false);
        if (shape.kind != 1 && shape.kind != 2 && shape.kind != 3) {
            return std::nullopt;
        }
        proof.add_source(
            shape.kind,
            shape.kind == 1 ? shape.width : 0,
            shape.signed_integer,
            {},
            field.name,
            0
        );
    }
    return proof;
}

auto provider_failure(const HostCallContract& contract) noexcept
    -> std::optional<evaluator::ResultTypes> {
    if (contract.failures.empty()) return evaluator::ResultTypes();
    const auto& failure = contract.failures.front();
    if (!failure.type.describe || failure.type.allow_cpp) return std::nullopt;
    return provider_record(failure.type.describe(), failure.module_path + "." + failure.name);
}

auto source_provider(const HostCallContract& contract, const OpaqueTypes& types) noexcept
    -> std::optional<evaluator::Provider> {
    const auto asynchronous = contract.execution == HostCallExecution::Async;
    if (contract.cpp_operation
        || contract.failures.size() > 1
        || !contract.source_signature || !contract.result.describe || contract.result.allow_cpp) {
        return std::nullopt;
    }
    const auto signature = std::string_view(*contract.source_signature);
    const auto prefix = asynchronous ? std::string_view("async fn(") : std::string_view("fn(");
    const auto result_start = signature.find(")->", prefix.size());
    const auto failures = signature.rfind(";throw(");
    if (!signature.starts_with(prefix) || result_start == std::string_view::npos
        || failures == std::string_view::npos || failures < result_start + 3) {
        return std::nullopt;
    }
    auto arguments = signature.substr(prefix.size(), result_start - prefix.size());
    const auto result_name = signature.substr(result_start + 3, failures - result_start - 3);
    const auto& result_type = contract.result.describe();
    auto result = provider_type(contract.result, true);
    auto result_proof = evaluator::ResultTypes();
    auto opaque_result = opaque_type(types, result_name, result_type);
    if (opaque_result) {
        result = {opaque_result->identity, evaluator::opaque_kind, 0, false};
        result_proof.add_source(evaluator::opaque_kind, 0, false, opaque_result->name, {}, 0);
    } else if (result_type.kind == HostTypeKind::Record) {
        auto proof = provider_record(result_type, result_type.name);
        if (!proof) return std::nullopt;
        result = {result_type.native_type, evaluator::record_kind, 0, false};
        result_proof = std::move(*proof);
    }
    if (result.kind == 0) {
        return std::nullopt;
    }
    auto failure = provider_failure(contract);
    if (!failure) {
        return std::nullopt;
    }
    auto parameters = evaluator::ProviderParameters();
    for (const auto& parameter : contract.parameters) {
        if (parameter.access == HostCallAccess::Write
            || !parameter.type.describe || parameter.type.allow_cpp) {
            return std::nullopt;
        }
        auto name = next_parameter(arguments);
        const auto access = parameter.access == HostCallAccess::Take
            ? evaluator::detail::take_access
            : evaluator::detail::read_access;
        if (name.starts_with("&&")) name.remove_prefix(2);
        if (const auto opaque = opaque_type(types, name, parameter.type.describe())) {
            parameters.add_native(opaque->name, access, opaque->identity);
        } else {
            const auto type = provider_type(parameter.type, false);
            if (type.kind == 0 || name.starts_with("native{")) return std::nullopt;
            parameters.add(type.kind, type.width, type.signed_integer, access);
        }
    }
    if (!arguments.empty()) return std::nullopt;
    return evaluator::Provider {
        std::move(parameters),
        result,
        std::move(result_proof),
        std::move(*failure),
        asynchronous ? &construct_provider : nullptr,
        std::move(opaque_result)
    };
}

auto provider_input_work(const evaluator::Arguments& arguments) noexcept -> std::size_t {
    auto work = arguments.size();
    for (std::size_t index = 0; index < arguments.size(); ++index) {
        const auto& argument = arguments.at(index);
        if (argument.access == evaluator::detail::read_access) {
            work = evaluator::sum_work(work, argument.object.clone_work());
        }
    }
    return work;
}

auto provider_argument(const evaluator::Object& value) noexcept -> HostValue {
    switch (value.kind()) {
        case 1: {
            const auto bits = value.integer();
            if (value.width() == 32 && value.signed_integer()) {
                return HostValue(std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(bits)));
            }
            if (value.width() == 8 && !value.signed_integer()) {
                return HostValue(static_cast<std::uint8_t>(bits));
            }
            return value.signed_integer() ? HostValue(std::bit_cast<std::int64_t>(bits))
                                          : HostValue(bits);
        }
        case 2: return HostValue(value.boolean());
        // The typed decoder charges the budget before copying the owned native carrier.
        case 3:
        case 4:  return HostValue(value.retain());
        case evaluator::opaque_kind: return HostValue(value.retain());
        default: std::terminate();
    }
}

auto provider_result(
    HostValue&& value,
    const evaluator::Provider& provider,
    HostLimits limits
) noexcept -> evaluator::Completion {
    using evaluator::Completion;
    using evaluator::Object;
    const auto& type = provider.result;
    switch (type.kind) {
        case 1: {
            auto bits = std::optional<std::uint64_t>();
            if (type.width == 32 && type.signed_integer) {
                if (const auto* number = std::get_if<std::int32_t>(&value)) {
                    bits = static_cast<std::uint64_t>(*number);
                }
            } else if (type.width == 8 && !type.signed_integer) {
                if (const auto* number = std::get_if<std::uint8_t>(&value)) {
                    bits = *number;
                }
            } else if (type.signed_integer) {
                if (const auto* number = std::get_if<std::int64_t>(&value)) {
                    bits = static_cast<std::uint64_t>(*number);
                }
            } else if (const auto* number = std::get_if<std::uint64_t>(&value)) {
                bits = *number;
            }
            if (bits) {
                auto result = evaluator::integer(*bits, type.width, type.signed_integer);
                if (result.alive() && result.integer() == *bits) {
                    return Completion(std::move(result), 0);
                }
            }
            break;
        }
        case 2:
            if (const auto* boolean = std::get_if<bool>(&value)) {
                return Completion(Object::own(*boolean), 0);
            }
            break;
        case 3:
            if (auto* text = std::get_if<std::string>(&value); text && hosting_valid_text(*text)) {
                const auto work = text->size();
                return Completion(evaluator::text(String::from_utf8(std::move(*text))), work);
            }
            break;
        case 4:
            if (auto* bytes = std::get_if<Bytes>(&value)) {
                const auto work = bytes->capacity();
                return Completion(evaluator::bytes(std::move(*bytes)), work);
            }
            break;
        case 7:
            if (std::holds_alternative<std::monostate>(value)) {
                return Completion(Object(), 0);
            }
            break;
        case evaluator::opaque_kind:
            if (auto* box = std::get_if<HostObjectRef>(&value)) {
                auto result = Object::seal(std::move(*box), provider.opaque_result);
                if (result.alive()) {
                    const auto work = result.payload_work();
                    return Completion(std::move(result), work);
                }
            }
            break;
        case evaluator::record_kind:
            if (std::holds_alternative<HostRecord>(value)) {
                auto encoded = carven::hosting::detail::provider_value(value, limits);
                if (!encoded) return Completion::stopped(encoded.error().message);
                const auto work = encoded->payload_work();
                return Completion(std::move(*encoded), work);
            }
            break;
        default: break;
    }
    return Completion::stopped("native provider result does not match its checked Source contract");
}

auto matches(
    const evaluator::Arguments& arguments,
    std::uint8_t kind,
    std::size_t width,
    bool signed_integer
) noexcept -> bool {
    if (kind != 1 || width != 32 || !signed_integer || arguments.size() != 1) {
        return false;
    }
    const auto& argument = arguments.at(0);
    return !argument.native
        && argument.access == evaluator::detail::read_access
        && argument.object.get<std::int32_t>();
}

auto invoke(const void* context, const evaluator::Arguments& arguments) noexcept
    -> evaluator::Completion {
    const auto& binding = *static_cast<const ScalarBinding*>(context);
    const auto values = std::array {HostValue(*arguments.at(0).object.get<std::int32_t>())};
    constexpr auto accesses = std::array {HostCallAccess::Read};
    const auto invocation =
        binding.call(binding.context, nullptr, 0, accesses, false, values, binding.limits, {});
    if (!invocation) {
        return evaluator::Completion::stopped();
    }
    const auto* outcome = std::get_if<HostOutcome>(&*invocation);
    const auto* value = outcome ? std::get_if<HostValue>(outcome) : nullptr;
    const auto* result = value ? std::get_if<std::int32_t>(value) : nullptr;
    if (!result) {
        return evaluator::Completion::stopped();
    }
    return evaluator::Completion(evaluator::Object::own(*result), 0);
}

struct ProviderBinding final {
    evaluator::Provider contract;
    HostServiceBinding binding;
    HostLimits limits;
    bool effects_permitted;
};

auto provider_values(
    const evaluator::Arguments& arguments,
    const HostCallContract& contract
) noexcept -> std::pair<std::vector<HostValue>, std::vector<HostCallAccess>> {
    auto values = std::vector<HostValue>();
    auto accesses = std::vector<HostCallAccess>();
    values.reserve(arguments.size());
    accesses.reserve(arguments.size());
    for (std::size_t index = 0; index < arguments.size(); ++index) {
        values.push_back(provider_argument(arguments.at(index).object));
        accesses.push_back(contract.parameters[index].access);
    }
    return {std::move(values), std::move(accesses)};
}

auto provider_failure_completion(
    const HostFailure& failure,
    const HostCallContract& contract,
    HostLimits limits
) noexcept -> evaluator::Completion {
    using evaluator::Completion;
    if (contract.failures.size() != 1
        || failure.module_path() != contract.failures.front().module_path
        || failure.name() != contract.failures.front().name) {
        return Completion::stopped("native provider returned an undeclared failure");
    }
    auto encoded = carven::hosting::detail::provider_value(failure.payload(), limits);
    if (!encoded) return Completion::stopped(encoded.error().message);
    const auto work = encoded->payload_work();
    return Completion::failure(std::move(*encoded), work, 0);
}

auto invoke_provider(const void* context, const evaluator::Arguments& arguments) noexcept
    -> evaluator::Completion {
    using evaluator::Completion;
    const auto& binding = *static_cast<const ProviderBinding*>(context);
    const auto& registration = HostServiceAccess::registration(binding.binding);
    auto [values, accesses] = provider_values(arguments, registration.contract);
    const auto call = registration.vm_call ? registration.vm_call : registration.call;
    auto invoked = call(
        registration.context,
        nullptr,
        0,
        accesses,
        bool(binding.contract.opaque_result),
        values,
        binding.limits,
        registration.contract.native_types
    );
    if (!invoked) {
        return Completion::stopped(invoked.error().message);
    }
    auto* outcome = std::get_if<HostOutcome>(&*invoked);
    if (auto* value = outcome ? std::get_if<HostValue>(outcome) : nullptr) {
        return provider_result(std::move(*value), binding.contract, binding.limits);
    }
    if (const auto* failure = outcome ? std::get_if<HostFailure>(outcome) : nullptr) {
        return provider_failure_completion(*failure, registration.contract, binding.limits);
    }
    return Completion::stopped("native provider result does not match its checked Source contract");
}

class ProviderCall final : public evaluator::Pending::Action {
    using Progress = evaluator::Pending::Progress;
    using Completion = evaluator::Completion;

public:
    ProviderCall(
        std::shared_ptr<const ProviderBinding> provider,
        const evaluator::Arguments& arguments
    ) noexcept
        : provider(std::move(provider)),
          environment {
              .limits = this->provider->limits,
              .providers = std::span(&this->provider->binding, 1),
          },
          context(HostContextAccess::make(environment)),
          arguments(arguments) {}

    auto advance() noexcept -> Progress override {
        if (!call && !cancelled && !HostContextAccess::stopped_error(context)) {
            call = start();
        }
        if (!call) {
            return Progress::Complete;
        }
        switch (call->advance()) {
            case HostTaskStatus::Runnable: return Progress::Runnable;
            case HostTaskStatus::Waiting:  return Progress::Waiting;
            case HostTaskStatus::Finished: return Progress::Complete;
        }
        std::terminate();
    }

    auto wait(std::optional<std::int64_t> deadline) noexcept -> bool override {
        return call && call->wait(deadline);
    }

    auto cancel() noexcept -> void override {
        cancelled = true;
        if (call) {
            call->cancel();
        }
    }

    auto take_completion(std::size_t) noexcept -> Completion override {
        if (const auto* stopped = HostContextAccess::stopped_error(context)) {
            return Completion::stopped(stopped->message);
        }
        if (!call) {
            return Completion::stopped();
        }
        auto outcome = call->take_result();
        if (!outcome) {
            return Completion::stopped(outcome.error().message);
        }
        if (auto* value = std::get_if<HostValue>(&*outcome)) {
            return provider_result(std::move(*value), provider->contract, environment.limits);
        }
        if (const auto* failure = std::get_if<HostFailure>(&*outcome)) {
            const auto& contract = HostServiceAccess::registration(provider->binding).contract;
            return provider_failure_completion(*failure, contract, environment.limits);
        }
        return Completion::stopped();
    }

private:
    auto start() noexcept -> std::unique_ptr<HostCall> {
        if (!provider->effects_permitted) {
            HostContextAccess::stop(
                context,
                hosting_error(HostErrorKind::Execution, "host effects are disabled for this call")
            );
            return nullptr;
        }
        const auto& registration = HostServiceAccess::registration(provider->binding);
        if (!provider->contract.parameters.matches(arguments)) {
            HostContextAccess::stop(
                context,
                hosting_error(HostErrorKind::Arguments, "native provider argument is no longer alive")
            );
            return nullptr;
        }
        auto [values, accesses] = provider_values(arguments, registration.contract);
        arguments = {};
        const auto invoke = registration.vm_call ? registration.vm_call : registration.call;
        auto invoked = invoke(
            registration.context,
            &context,
            0,
            accesses,
            bool(provider->contract.opaque_result),
            values,
            environment.limits,
            registration.contract.native_types
        );
        if (!invoked) {
            HostContextAccess::stop(context, std::move(invoked.error()));
            return nullptr;
        }
        const auto pending = std::get_if<std::unique_ptr<HostCall>>(&*invoked);
        return pending ? std::move(*pending) : nullptr;
    }

    std::shared_ptr<const ProviderBinding> provider;
    HostEnvironment environment;
    HostCallContext context;
    evaluator::Arguments arguments;
    std::unique_ptr<HostCall> call;
    bool cancelled = false;
};

auto construct_provider(
    std::shared_ptr<const void> context,
    const evaluator::Arguments& arguments
) noexcept -> evaluator::Pending {
    return evaluator::Pending(
        std::make_shared<ProviderCall>(
            std::static_pointer_cast<const ProviderBinding>(std::move(context)),
            arguments
        )
    );
}

} // namespace

namespace carven::hosting::detail {

auto make_catalog(HostSessionOptions options) noexcept -> std::expected<Catalog, HostError> {
    auto types = OpaqueTypes();
    const auto register_types = [&](std::span<const HostNativeType> registrations) noexcept
        -> std::expected<void, HostError> {
        for (const auto& type : registrations) {
            if (type.name.empty() || !type.type || !type.alive || !type.work) {
                return std::unexpected(
                    hosting_error(HostErrorKind::Signature, "invalid opaque native type")
                );
            }
            const auto found = std::ranges::find_if(types, [&](const auto& candidate) noexcept {
                return candidate->name == type.name;
            });
            if (found != types.end()) {
                if ((*found)->identity != type.type) {
                    return std::unexpected(hosting_error(
                        HostErrorKind::Signature,
                        "conflicting native type registrations: " + type.name
                    ));
                }
                continue;
            }
            types.push_back(std::make_shared<const evaluator::OpaqueType>(
                evaluator::OpaqueType {type.name, type.type, type.alive, type.work}
            ));
        }
        return {};
    };
    auto registered = register_types(options.calls.native_types);
    if (!registered) return std::unexpected(std::move(registered.error()));
    for (const auto& entry : options.entries) {
        registered = register_types(HostEntryAccess::registration(entry).contract.native_types);
        if (!registered) return std::unexpected(std::move(registered.error()));
    }
    for (const auto& service : options.services) {
        registered = register_types(HostServiceAccess::registration(service).contract.native_types);
        if (!registered) return std::unexpected(std::move(registered.error()));
    }
    auto entries = std::vector<evaluator::Entry>();
    entries.reserve(options.services.size());
    for (const auto& service : options.services) {
        const auto& registration = HostServiceAccess::registration(service);
        const auto& contract = registration.contract;
        if (contract.name.empty() || registration.call == nullptr) {
            return std::unexpected(hosting_error(HostErrorKind::Arguments, "invalid host binding"));
        }
        auto provider = source_provider(contract, types);
        const auto scalar = !provider && cpp_scalar(contract) && registration.cancel == nullptr;
        const auto compiled_only = !provider && !scalar && !options.entries.empty()
            && registration.native.key != nullptr && registration.native.target != nullptr;
        if (!provider && !scalar && !compiled_only) {
            return std::unexpected(
                hosting_error(HostErrorKind::Signature, "unsupported hosting binding contract")
            );
        }
        const auto name = std::string_view(contract.name);
        const auto kind = scalar ? std::uint8_t(0) : evaluator::provider_kind;
        if (std::ranges::any_of(entries, [kind, name](const auto& entry) {
                return entry.kind == kind && entry.name.as_str() == name;
            })) {
            return std::unexpected(
                hosting_error(HostErrorKind::Arguments, "duplicate host binding: " + contract.name)
            );
        }
        auto entry = evaluator::Entry {
            .kind = kind,
            .name = carven::runtime::String::from_str(name),
            .static_execution = scalar && registration.static_effects.has_value(),
            .environment_effects = registration.static_effects == HostServiceEffects::Environment,
            .supported = !compiled_only,
            .result = evaluator::carrier_type<std::int32_t>(),
            .matches = &matches,
            .input_work = [](const evaluator::Arguments&) noexcept { return std::size_t(0); },
            .call = {},
        };
        if (provider) {
            entry.source_signature = carven::runtime::String::from_str(*contract.source_signature);
            const auto owner = std::make_shared<ProviderBinding>(ProviderBinding {
                std::move(*provider),
                service,
                options.calls.limits,
                !entry.environment_effects || options.calls.allow_host_effects
            });
            entry.provider = &owner->contract;
            if (!entry.provider->construct) {
                entry.call.invoke = &invoke_provider;
            }
            entry.context = owner;
            entry.input_work = &provider_input_work;
        } else if (scalar) {
            entry.call.invoke = &invoke;
            entry.context = std::make_shared<ScalarBinding>(
                ScalarBinding {registration.call, registration.context, options.calls.limits}
            );
        }
        // Leaving the compiled-only name present without a Provider rejects a
        // source replacement that declares it. Compiled calls use its native binding.
        entries.push_back(std::move(entry));
    }
    return Catalog(std::move(entries), options.calls.allow_host_effects, std::move(types));
}

} // namespace carven::hosting::detail
