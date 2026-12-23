#include "execution.hpp"

#include "binding.hpp"
#include "input.hpp"
#include "real.hpp"

#include <carven/runtime/execution/time.hpp>
#include <carven/runtime/io/print.hpp>
#include <carven/std/providers/bindings.hpp>

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <exception>
#include <format>
#include <functional>
#include <limits>
#include <tuple>
#include <type_traits>
#include <utility>

namespace carven::evaluation::native {

using carven::runtime::Slice;
using carven::runtime::String;
using carven::runtime::Vector;
using carven::standard::native::Payload;
using carven::standard::native::sum_work;

using carven::runtime::hosting::detail::ObjectAccess;

auto Object::untyped(ObjectReference reference) noexcept -> Object {
    auto result = Object();
    result.reference = std::move(reference);
    return result;
}

auto Object::seal(ObjectReference reference, std::shared_ptr<const OpaqueType> type) noexcept
    -> Object {
    if (!type || ObjectAccess::resolve(reference, type->identity) == nullptr
        || !ObjectAccess::copyable(reference) || !type->alive(reference)) {
        return {};
    }
    auto result = untyped(std::move(reference));
    result.opaque = std::move(type);
    return result;
}

auto Object::alive() const noexcept -> bool {
    return reference.alive() && (!opaque || opaque->alive(reference));
}

auto Object::matches_opaque(std::string_view name) const noexcept -> bool {
    return opaque && opaque->name == name && alive();
}

auto Object::opaque_name() const noexcept -> std::string_view {
    return opaque ? std::string_view(opaque->name) : std::string_view();
}

auto Object::clone() const noexcept -> Object {
    if (!alive()) return {};
    if (opaque) return seal(ObjectAccess::copy_value(reference), opaque);
    return operations ? operations->clone(*this) : Object();
}

auto Object::payload_work() const noexcept -> std::size_t {
    if (!alive()) return 0;
    if (opaque) return opaque->work(reference);
    return operations ? operations->payload_work(*this) : 0;
}

auto Object::clone_work() const noexcept -> std::size_t {
    if (!alive()) return 0;
    if (opaque) return opaque->work(reference);
    return operations ? operations->clone_work(*this) : 0;
}

auto Object::kind() const noexcept -> std::uint8_t {
    if (!alive()) return 0;
    if (opaque) return opaque_kind;
    return operations ? operations->carrier.kind : 0;
}

auto Object::width() const noexcept -> std::size_t {
    return operations == nullptr ? 0 : operations->carrier.width;
}

auto Object::signed_integer() const noexcept -> bool {
    return operations != nullptr && operations->carrier.signed_integer;
}

auto Object::integer() const noexcept -> std::uint64_t {
#define CARVEN_EVALUATION_READ_INTEGER(T)                                                          \
    if (const auto* value = view<T>()) {                                                           \
        return static_cast<std::uint64_t>(*value);                                                 \
    }
    CARVEN_EVALUATION_READ_INTEGER(std::int8_t);
    CARVEN_EVALUATION_READ_INTEGER(std::uint8_t);
    CARVEN_EVALUATION_READ_INTEGER(std::int16_t);
    CARVEN_EVALUATION_READ_INTEGER(std::uint16_t);
    CARVEN_EVALUATION_READ_INTEGER(std::int32_t);
    CARVEN_EVALUATION_READ_INTEGER(std::uint32_t);
    CARVEN_EVALUATION_READ_INTEGER(std::int64_t);
    CARVEN_EVALUATION_READ_INTEGER(std::uint64_t);
    if constexpr (!std::same_as<std::ptrdiff_t, std::int64_t>) {
        CARVEN_EVALUATION_READ_INTEGER(std::ptrdiff_t);
    }
    if constexpr (!std::same_as<std::size_t, std::uint64_t>) {
        CARVEN_EVALUATION_READ_INTEGER(std::size_t);
    }
#undef CARVEN_EVALUATION_READ_INTEGER
    assert(false);
    return 0;
}

auto Object::boolean() const noexcept -> bool {
    assert(view<bool>());
    return *view<bool>();
}

auto Object::real() const noexcept -> double {
    assert(view<double>());
    return *view<double>();
}

auto Object::real32() const noexcept -> float {
    assert(view<float>());
    return *view<float>();
}

namespace {

constexpr auto real_types = std::string_view("\0aAeEfFgG", 9);

auto valid_real_format(std::uint32_t sign, std::int32_t precision, std::uint32_t type) noexcept
    -> bool {
    return (sign == 0 || sign == ' ' || sign == '+' || sign == '-')
        && precision >= -1
        && type < 128
        && real_types.find(static_cast<char>(type)) != std::string_view::npos;
}

// formatted_size requires a checked literal. Use the same checked spec for the write.
template<class T>
auto render_real(
    T value,
    std::uint32_t sign,
    bool alternate,
    std::int32_t precision,
    std::uint32_t type,
    std::size_t limit
) noexcept -> String {
    using Spec = std::format_string<T&, std::int32_t&>;
#define CARVEN_REAL_SPECS(T) {"{:" T "}", "{:#" T "}", "{:.{}" T "}", "{:#.{}" T "}"}
    static constexpr Spec specs[][4] = {
        CARVEN_REAL_SPECS(""),
        CARVEN_REAL_SPECS("a"),
        CARVEN_REAL_SPECS("A"),
        CARVEN_REAL_SPECS("e"),
        CARVEN_REAL_SPECS("E"),
        CARVEN_REAL_SPECS("f"),
        CARVEN_REAL_SPECS("F"),
        CARVEN_REAL_SPECS("g"),
        CARVEN_REAL_SPECS("G"),
    };
#undef CARVEN_REAL_SPECS
    static_assert(std::size(specs) == real_types.size());
    const auto row = real_types.find(static_cast<char>(type));
    const auto spec = specs[row][(precision >= 0 ? 2 : 0) + alternate];
    const auto prefix = (sign == '+' || sign == ' ') && !std::signbit(value);
    const auto count = std::formatted_size(spec, value, precision);
    if (count > limit || prefix > limit - count) {
        return {};
    }
    auto result = std::string(count + prefix, '\0');
    if (prefix) {
        result[0] = static_cast<char>(sign);
    }
    std::format_to(result.data() + prefix, spec, value, precision);
    return String::from_utf8(std::move(result));
}

} // namespace

auto format_real(
    bool single,
    std::uint64_t bits,
    std::uint32_t sign,
    bool alternate,
    std::int32_t precision,
    std::uint32_t presentation,
    std::size_t limit
) noexcept -> String {
    if (!valid_real_format(sign, precision, presentation)
        || (precision >= 0 && static_cast<std::size_t>(precision) > limit)) {
        return {};
    }
    return single
        ? render_real(
              real32_from_bits(static_cast<std::uint32_t>(bits)),
              sign,
              alternate,
              precision,
              presentation,
              limit
          )
        : render_real(real64_from_bits(bits), sign, alternate, precision, presentation, limit);
}

namespace {

struct RealWork final : carven::standard::native::FreshResult {
    static auto invoke(
        decltype(&format_real) operation,
        std::size_t allowance,
        bool single,
        std::uint64_t bits,
        std::uint32_t sign,
        bool alternate,
        std::int32_t precision,
        std::uint32_t presentation,
        std::size_t limit
    ) noexcept -> Completion {
        if (!valid_real_format(sign, precision, presentation)) {
            return Completion::stopped("invalid floating format specification");
        }
        auto value = operation(
            single,
            bits,
            sign,
            alternate,
            precision,
            presentation,
            std::min(allowance, limit)
        );
        if (value.empty()) {
            return Completion::exhausted();
        }
        return detail::complete_result<&format_real, RealWork>(std::move(value));
    }
};

} // namespace

auto Object::text() const noexcept -> String {
    assert(view<String>());
    return *view<String>();
}

auto Object::take_text() noexcept -> String {
    if (auto* owner = get<String>()) {
        return std::exchange(*owner, {}).into_owned();
    }
    assert(view<String>());
    return *view<String>();
}

auto Object::length() const noexcept -> std::size_t {
    assert(alive());
    return operations->sequence_size(*this, false);
}

auto Object::capacity() const noexcept -> std::size_t {
    assert(alive());
    return operations->sequence_size(*this, true);
}

auto Object::byte_at(std::size_t index) const noexcept -> std::uint8_t {
    const auto* values = view<Vector<std::uint8_t>>();
    assert(values);
    return values->at(index, carven::runtime::SourceSite::native());
}

auto Object::text_at(std::size_t index) const noexcept -> String {
    const auto* values = view<Vector<String>>();
    assert(values);
    return values->at(index, carven::runtime::SourceSite::native());
}

auto Object::take_source_field(std::size_t index) noexcept -> Object {
    return alive() ? operations->take_source_field(*this, index) : Object();
}

auto Object::source_case() const noexcept -> std::size_t {
    return alive() ? operations->source_case(*this) : static_cast<std::size_t>(-1);
}

auto CarrierType::child(std::size_t index) const noexcept -> CarrierType {
    return index < arity ? elements[index] : CarrierType {};
}

auto CarrierType::source_value(Arguments& fields, std::size_t selected) const noexcept -> Object {
    return source_value(fields, selected, fields.size());
}

auto CarrierType::source_value(
    Arguments& fields,
    std::size_t selected,
    std::size_t capacity
) const noexcept -> Object {
    return construct == nullptr ? Object() : construct(fields, selected, capacity);
}

auto Arguments::add(Object object, std::uint8_t access, bool native) noexcept -> void {
    values.push_back({std::move(object), access, native});
}

auto Arguments::add_source(ResultTypes type) noexcept -> void {
    sources.emplace_back(values.size(), std::move(type));
    values.push_back({Object(), detail::read_access, false});
}

auto Arguments::source_at(std::size_t index) const noexcept -> const ResultTypes* {
    for (const auto& [position, type] : sources) {
        if (index == position) {
            return &type;
        }
    }
    return nullptr;
}

auto Arguments::fill_source(std::size_t index, Object value) noexcept -> void {
    assert(source_at(index) != nullptr && !values[index].object.alive());
    values[index].object = std::move(value);
}

auto ResultTypes::add(
    std::uint8_t kind,
    std::size_t width,
    bool signed_integer,
    std::string_view name
) noexcept -> void {
    add_source(kind, width, signed_integer, name, {}, 0);
}

auto ResultTypes::add_source(
    std::uint8_t kind,
    std::size_t width,
    bool signed_integer,
    std::string_view name,
    std::string_view label,
    std::size_t arity
) noexcept -> void {
    elements.push_back(
        {kind, width, signed_integer, String::from_str(name), String::from_str(label), arity, 0}
    );
}

auto ResultTypes::add_failure(ResultTypes proof) noexcept -> void {
    failures.push_back(std::move(proof));
}

auto ResultTypes::add_numeric_case(std::string_view label, std::uint64_t discriminant) noexcept
    -> void {
    elements.push_back({case_kind, 0, false, {}, String::from_str(label), 0, discriminant});
}

auto ResultTypes::matches_source(const CarrierType& root) const noexcept -> bool {
    auto position = std::size_t(0);
    const auto match = [&](auto&& self, const CarrierType& shape) noexcept -> bool {
        if (position == elements.size()) {
            return false;
        }
        const auto& expected = elements[position++];
        if (shape.kind != expected.kind
            || shape.arity != expected.arity
            || shape.source_name != expected.name.as_str()
            || shape.label != expected.label.as_str()
            || shape.discriminant != expected.discriminant
            || ((shape.kind == 1 || shape.kind == numeric_kind)
                && (shape.width != expected.width
                    || shape.signed_integer != expected.signed_integer))) {
            return false;
        }
        for (auto index = std::size_t(0); index < shape.arity; ++index) {
            if (!self(self, shape.elements[index])) {
                return false;
            }
        }
        return true;
    };
    return match(match, root) && position == elements.size();
}

auto ResultTypes::same_source(const ResultTypes& other) const noexcept -> bool {
    return elements == other.elements;
}

Completion::Completion(Object result, std::size_t work) noexcept
    : result(std::move(result)),
      construction(work) {}

Completion::Completion(std::vector<Object> values, std::size_t work) noexcept
    : elements(std::move(values)),
      construction(work) {}

auto Completion::failure(Object value, std::size_t work, std::size_t index) noexcept -> Completion {
    auto completion = Completion(std::move(value), work);
    completion.disposition = index + 2;
    return completion;
}

auto Completion::stopped() noexcept -> Completion {
    auto completion = Completion();
    completion.disposition = 1;
    return completion;
}

auto Completion::stopped(std::string_view message) noexcept -> Completion {
    auto completion = stopped();
    completion.result = Object::own(String::from_str(message));
    return completion;
}

auto Completion::take_stop_message(std::string_view fallback) noexcept -> String {
    assert(is_stopped());
    if (auto* message = result.get<String>()) {
        return std::move(*message);
    }
    return String::from_str(fallback);
}

auto Completion::take_element(std::size_t index) noexcept -> Object {
    assert(index < elements.size());
    return std::exchange(elements[index], {});
}

auto Completion::take_value() noexcept -> Object {
    return std::exchange(result, {});
}

auto take_completion_value(Completion& completion) noexcept -> Object {
    return completion.take_value();
}

auto take_completion_element(Completion& completion, std::size_t index) noexcept -> Object {
    return completion.take_element(index);
}

auto Completion::take_output(std::size_t index) noexcept -> String {
    assert(index < output.size());
    return std::move(output[index].text);
}

auto Completion::output_error(std::size_t index) const noexcept -> bool {
    assert(index < output.size());
    return output[index].error;
}

auto Completion::element_payload_work() const noexcept -> std::size_t {
    auto work = std::size_t(0);
    for (const auto& value : elements) {
        work = sum_work(work, value.payload_work());
    }
    return work;
}

Pending::Pending(std::shared_ptr<Action> input) noexcept
    : action(std::move(input)) {}

auto Pending::advance() noexcept -> Progress {
    if (!action || carven::runtime::execution::detail::current_task != nullptr) {
        return Progress::Complete;
    }
    return action->advance();
}

auto Pending::poll() noexcept -> Progress {
    if (!action || carven::runtime::execution::detail::current_task != nullptr) {
        return Progress::Complete;
    }
    return action->poll();
}

auto Pending::external_wakeup() const noexcept -> bool {
    return action && action->external_wakeup();
}

auto Pending::wait(std::optional<std::int64_t> deadline) noexcept -> bool {
    return action
        && carven::runtime::execution::detail::current_task == nullptr
        && action->wait(deadline);
}

auto Pending::wait_until(bool limited, std::int64_t deadline) noexcept -> bool {
    return wait(limited ? std::optional(deadline) : std::nullopt);
}

auto Pending::cancel() noexcept -> void {
    if (action && carven::runtime::execution::detail::current_task == nullptr) {
        action->cancel();
    }
}

auto Pending::take_completion(std::size_t allowance) noexcept -> Completion {
    if (!action || carven::runtime::execution::detail::current_task != nullptr) {
        return Completion::stopped();
    }
    const auto selected = std::exchange(action, {});
    return selected->take_completion(allowance);
}

auto Pending::finish() noexcept -> Completion {
    while (true) {
        switch (advance()) {
            case Progress::Complete: return take_completion();
            case Progress::Runnable: break;
            case Progress::Waiting:
                carven::runtime::execution::detail::require_protocol(wait());
                break;
        }
    }
}

InputQueue::InputQueue() noexcept : waiters(std::make_shared<InputWaiters>()) {}

auto InputQueue::read(std::uint8_t mode, std::size_t limit, std::size_t allowance) const noexcept -> Pending {
    return Pending(std::make_shared<detail::InputRead>(waiters, mode, limit, allowance));
}

auto input_queue() noexcept -> InputQueue { return InputQueue(); }

auto timer(std::int64_t deadline) noexcept -> Pending {
    return Pending(
        std::make_shared<detail::ColdAction<void>>(
            carven::runtime::execution::sleep_until(deadline)
        )
    );
}

auto monotonic() noexcept -> std::int64_t {
    return carven::runtime::execution::now();
}

Catalog::Catalog(std::vector<Entry> values, bool allow_environment) noexcept
    : Catalog(
          std::move(values),
          allow_environment ? CatalogMode::Standard : CatalogMode::NoEnvironment
      ) {}

Catalog::Catalog(std::vector<Entry> values, CatalogMode mode) noexcept
    : entries(std::make_shared<const std::vector<Entry>>(std::move(values))),
      mode(mode) {}

Catalog::Catalog(
    std::vector<Entry> values,
    bool allow_environment,
    std::vector<std::shared_ptr<const OpaqueType>> types
) noexcept
    : Catalog(std::move(values), allow_environment) {
    opaque_types = std::make_shared<const decltype(types)>(std::move(types));
}

auto Catalog::find_opaque(std::string_view name) const noexcept
    -> std::shared_ptr<const OpaqueType> {
    if (opaque_types) {
        for (const auto& type : *opaque_types) {
            if (type->name == name) return type;
        }
    }
    return {};
}

auto Catalog::opaque_text(std::string_view name, String text) const noexcept -> Object {
    auto type = find_opaque(name);
    if (!type || type->identity != carven::runtime::hosting::detail::type_key<std::string>()) {
        return {};
    }
    return Object::seal(ObjectReference::own(std::move(text).into_utf8()), std::move(type));
}

auto Catalog::opaque_value(std::string_view name, const Object& value) const noexcept -> Object {
    const auto bound = Object::seal(value.retain(), find_opaque(name));
    return bound.clone();
}

auto Catalog::empty() const noexcept -> bool {
    return (!entries || entries->empty()) && (!opaque_types || opaque_types->empty());
}

namespace {

auto matches_result(
    const std::vector<Entry>& entries,
    const CarrierType& carrier,
    std::uint8_t kind,
    std::size_t width,
    bool signed_integer,
    std::string_view name
) noexcept -> bool {
    if (kind != 0) {
        return carrier.kind == kind
            && (kind != 1 || (carrier.width == width && carrier.signed_integer == signed_integer));
    }
    if (carrier.kind == tuple_kind || carrier.kind == record_kind || carrier.kind == enum_kind) {
        return false;
    }
    if (name.empty()) {
        return true;
    }
    for (const auto& conversion : entries) {
        if (conversion.kind == 3
            && conversion.supported
            && conversion.name == name
            && conversion.result.identity == carrier.identity) {
            return true;
        }
    }
    return false;
}

} // namespace

auto Catalog::resolve(
    std::uint8_t kind,
    std::string_view name,
    std::uint8_t result_kind,
    std::size_t result_width,
    bool result_signed,
    std::string_view result_name,
    const ResultTypes& result_types,
    const Arguments& arguments
) const noexcept -> Selected {
    auto result = Selected();
    result.catalog = entries;
    auto named = false;
    auto unsupported = false;
    if (entries) {
        for (const auto& entry : *entries) {
            if (entry.kind != kind) {
                continue;
            }
            auto entry_name = entry.name.as_str();
            if (kind == 1 || kind == 2) {
                const auto separator = entry_name.rfind("::");
                if (separator != std::string_view::npos) {
                    entry_name.remove_prefix(separator + 2);
                }
            }
            if (entry_name != name) {
                continue;
            }
            named = true;
            if (!entry.supported) {
                unsupported = true;
                continue;
            }
            if (arguments.has_sources() && entry.parameter == nullptr) {
                continue;
            }
            if (!entry.matches(arguments, result_kind, result_width, result_signed)) {
                continue;
            }
            if (!matches_result(
                    *entries,
                    entry.result,
                    result_kind,
                    result_width,
                    result_signed,
                    result_name
                )) {
                continue;
            }
            if ((result_kind == record_kind
                 || result_kind == enum_kind
                 || result_kind == numeric_kind
                 || result_kind == vector_kind)
                && !result_types.matches_source(entry.result)) {
                continue;
            }
            if (result_kind == tuple_kind) {
                if (entry.result.arity != result_types.elements.size()) {
                    continue;
                }
                auto exact = true;
                for (auto index = std::size_t(0); index < entry.result.arity; ++index) {
                    const auto& leaf = result_types.elements[index];
                    if (!matches_result(
                            *entries,
                            entry.result.elements[index],
                            leaf.kind,
                            leaf.width,
                            leaf.signed_integer,
                            leaf.name.as_str()
                        )) {
                        exact = false;
                        break;
                    }
                }
                if (!exact) {
                    continue;
                }
            }
            if (entry.failures.size() != result_types.failures.size()) {
                continue;
            }
            auto indices = std::vector<std::size_t>();
            for (const auto& failure : entry.failures) {
                const auto index = indices.size();
                for (std::size_t expected = 0; expected < result_types.failures.size();
                     ++expected) {
                    if (result_types.failures[expected].matches_source(failure)
                        && std::find(indices.begin(), indices.end(), expected) == indices.end()) {
                        indices.push_back(expected);
                        break;
                    }
                }
                if (indices.size() == index) {
                    break;
                }
            }
            if (indices.size() != entry.failures.size()) {
                continue;
            }
            if (result.entry != nullptr) {
                result.entry = nullptr;
                result.error =
                    String::from_str("native operation has ambiguous exact-carrier bindings");
                return result;
            }
            result.entry = &entry;
            result.failure_indices = std::move(indices);
        }
    }
    if (!result.entry) {
        if (!named && mode == CatalogMode::ProjectQuery) {
            result.error = String::from_str("native operation is not permitted in a project query");
            return result;
        }
        result.error = String::from_str(
            !named ? "native operation has no registered implementation"
                : unsupported
                ? "native operation requires an unsupported carrier or execution contract"
                : "native operation does not match its exact-carrier and access contract"
        );
    }
    return result;
}

auto ProviderParameters::add(
    std::uint8_t kind,
    std::size_t width,
    bool signed_integer,
    std::uint8_t access
) noexcept -> void {
    parameters.push_back({kind, kind == 1 ? width : 0, signed_integer, access});
}

auto ProviderParameters::add_native(
    std::string_view name,
    std::uint8_t access,
    const void* identity
) noexcept -> void {
    parameters.push_back({opaque_kind, 0, false, access, std::string(name), identity});
}

auto ProviderParameters::matches(const Arguments& arguments) const noexcept -> bool {
    if (arguments.size() != parameters.size()) {
        return false;
    }
    for (auto index = std::size_t(0); index < parameters.size(); ++index) {
        const auto& expected = parameters[index];
        const auto& argument = arguments.at(index);
        const auto& value = argument.object;
        if ((argument.native && expected.kind != opaque_kind)
            || argument.access != expected.access
            || !value.alive()
            || value.kind() != expected.kind
            || (expected.kind == 1
                && (value.width() != expected.width
                    || value.signed_integer() != expected.signed_integer))
            || (expected.kind == opaque_kind
                && (!value.matches_opaque(expected.native_name)
                    || ObjectAccess::resolve(value.retain(), expected.native_type) == nullptr))) {
            return false;
        }
    }
    return true;
}

auto provider_parameters() noexcept -> ProviderParameters {
    return ProviderParameters();
}

auto Catalog::accepts_provider(
    std::string_view name,
    std::string_view signature,
    const ProviderParameters& parameters,
    std::uint8_t result_kind,
    std::size_t result_width,
    bool result_signed,
    const ResultTypes& result,
    const ResultTypes& failure,
    bool asynchronous
) const noexcept -> bool {
    return !entries || std::ranges::none_of(*entries, [&](const Entry& entry) {
        return entry.kind == provider_kind
            && entry.name.as_str() == name
            && (entry.source_signature.as_str() != signature
                || !entry.provider
                || (entry.provider->construct != nullptr) != asynchronous
                || entry.provider->parameters != parameters
                || !entry.provider->result_proof.same_source(result)
                || !entry.provider->failure.same_source(failure)
                || !matches_result(
                    *entries,
                    entry.provider->result,
                    result_kind,
                    result_width,
                    result_signed,
                    {}
                ));
    });
}

auto Catalog::resolve_provider(
    std::string_view name,
    std::string_view signature,
    std::uint8_t result_kind,
    std::size_t result_width,
    bool result_signed,
    const Arguments& arguments,
    bool asynchronous
) const noexcept -> Selected {
    auto result = Selected();
    result.catalog = entries;
    auto named = false;
    if (entries) {
        for (const auto& entry : *entries) {
            if (entry.kind != provider_kind || entry.name.as_str() != name) {
                continue;
            }
            named = true;
            if (!entry.supported
                || entry.provider == nullptr
                || entry.source_signature.as_str() != signature
                || (entry.provider->construct != nullptr) != asynchronous
                || !entry.provider->parameters.matches(arguments)
                || !matches_result(
                    *entries,
                    entry.provider->result,
                    result_kind,
                    result_width,
                    result_signed,
                    {}
                )) {
                continue;
            }
            if (result.entry != nullptr) {
                result.entry = nullptr;
                result.error =
                    String::from_str("native provider has ambiguous exact-contract bindings");
                return result;
            }
            result.entry = &entry;
        }
    }
    if (!result.entry) {
        if (!named && mode == CatalogMode::ProjectQuery) {
            result.error = String::from_str("native provider is not permitted in a project query");
            return result;
        }
        result.error = String::from_str(
            named ? "native provider does not match its checked Source contract"
                  : "native provider has no registered implementation"
        );
    }
    return result;
}

auto Selected::static_execution() const noexcept -> bool {
    return entry && entry->static_execution;
}

auto Selected::environment_effects() const noexcept -> bool {
    return entry && entry->environment_effects;
}

auto Selected::blocks_reuse() const noexcept -> bool {
    return entry && !entry->telemetry_only;
}

auto Selected::input_work(const Arguments& arguments) const noexcept -> std::size_t {
    return entry->input_work(arguments);
}

auto Selected::parameter(std::size_t index) const noexcept -> CarrierType {
    return entry && entry->parameter ? entry->parameter(index) : CarrierType {};
}

auto Selected::inputs_ready(const Arguments& arguments) const noexcept -> bool {
    return entry && entry->inputs_ready && entry->inputs_ready(arguments);
}

auto Selected::invoke(const Arguments& arguments) const noexcept -> Completion {
    auto completion = entry->call.invoke(entry->context.get(), arguments);
    // Provider completions already use the checked source failure order.
    if (completion.failed() && entry->kind != provider_kind) {
        completion.disposition = failure_indices[completion.failure_index()] + 2;
    }
    return completion;
}

auto Selected::invoke_captured(
    Arguments arguments,
    bool record_output,
    bool live_output,
    std::size_t construction_limit
) const noexcept -> Completion {
    struct Capture final {
        std::vector<Completion::OutputChunk> output;
        std::size_t remaining;
        bool recording;
        bool live;
        bool exhausted = false;

        static auto write(void* context, bool error, std::string_view text) noexcept -> void {
            auto& capture = *static_cast<Capture*>(context);
            if (!capture.recording || capture.exhausted) {
                return;
            }
            if (text.size() > capture.remaining) {
                capture.exhausted = true;
                return;
            }
            capture.remaining -= text.size();
            if (capture.live) {
                auto* stream = error ? stderr : stdout;
                if (std::fwrite(text.data(), 1, text.size(), stream) != text.size()) {
                    std::terminate();
                }
                return;
            }
            if (!capture.output.empty() && capture.output.back().error == error) {
                capture.output.back().text.append(text);
            } else {
                capture.output.push_back({error, String::from_str(text)});
            }
        }
    };

    auto capture = Capture {{}, construction_limit, record_output, live_output};
    auto completion = [&]() noexcept {
        const auto scope = carven::runtime::PrintCapture(&capture, &Capture::write);
        arguments.allowance = construction_limit;
        return invoke(arguments);
    }();
    completion.output = std::move(capture.output);
    completion.printed = construction_limit - capture.remaining;
    completion.output_exhausted = capture.exhausted;
    return completion;
}

auto Selected::construct(const Arguments& arguments) const noexcept -> Pending {
    assert(entry && (entry->kind == cold_kind || entry->kind == provider_kind));
    if (entry->kind == provider_kind) {
        return entry->provider->construct(entry->context, arguments);
    }
    auto pending = entry->call.construct(arguments);
    pending.static_allowed = entry->static_execution;
    return pending;
}

auto CatalogBuilder::add(std::span<const Registration> registrations) noexcept -> void {
    for (const auto& registration : registrations) {
        const auto& adapter = *registration.adapter;
        const auto supported = adapter.result != nullptr;
        entries.push_back(
            Entry {
                .kind = adapter.kind,
                .name = String::from_str(registration.name),
                .static_execution = supported && registration.static_execution,
                .environment_effects = registration.effects,
                .supported = supported,
                .result = supported ? adapter.result() : CarrierType {},
                .matches = adapter.matches,
                .input_work = adapter.input_work,
                .call = adapter.call,
                .parameter = adapter.parameter,
                .inputs_ready = adapter.inputs_ready,
                .failures = adapter.failures ? adapter.failures() : std::span<const CarrierType> {},
                .telemetry_only = registration.telemetry_only,
            }
        );
    }
}

namespace {

template<bool Query, typename Operation, typename Conversion>
constexpr auto visit_catalog(Operation operation, Conversion conversion) noexcept -> void {
    operation.template operator()<&real_bits>("carven::evaluation::native::real_bits", false, true);
    operation.template operator()<&real64_from_bits>(
        "carven::evaluation::native::real64_from_bits",
        false,
        true
    );
    operation.template operator()<&real32_from_bits>(
        "carven::evaluation::native::real32_from_bits",
        false,
        true
    );
    operation
        .template operator()<&real32_bits>("carven::evaluation::native::real32_bits", false, true);
    operation.template operator()<&format_real, RealWork>(
        "carven::evaluation::native::format_real",
        false,
        true
    );
    const auto telemetry = [&operation]<auto Function>(std::string_view name, bool effects) noexcept {
        operation.template operator()<Function>(name, effects, true, true);
    };
    carven::standard::detail::visit_bindings(operation, conversion, Query, telemetry);
    if constexpr (!Query) {
        operation.template operator()<&carven::standard::process::read>(
            "carven::standard::process::read",
            true,
            false
        );
        operation.template operator()<&carven::standard::process::wait>(
            "carven::standard::process::wait",
            true,
            false
        );
        operation.template operator()<&carven::standard::process::write>(
            "carven::standard::process::write",
            true,
            false
        );
        operation.template operator()<&carven::runtime::execution::now>(
            "carven::runtime::execution::now",
            true,
            true
        );
    }
}

template<bool Query>
consteval auto registrations() {
    constexpr auto length = [] {
        auto count = std::size_t(0);
        visit_catalog<Query>(
            [&]<auto, typename = void>(auto...) noexcept { ++count; },
            [&]<typename, typename>(auto...) noexcept { ++count; }
        );
        return count;
    }();
    auto table = std::array<Registration, length> {};
    auto next = std::size_t(0);
    visit_catalog<Query>(
        [&]<auto Function, typename Work = carven::standard::native::OperationWork<Function>>(
            std::string_view name,
            bool effects,
            bool static_execution = true,
            bool telemetry = false
        ) noexcept {
            table[next++] =
                operation_binding<Function, Work>(name, effects, static_execution, telemetry);
        },
        [&]<typename From, typename To>(std::string_view name) noexcept {
            table[next++] = conversion_binding<From, To>(name);
        }
    );
    return table;
}

constexpr auto standard_registrations = registrations<false>();
constexpr auto query_registrations = registrations<true>();

} // namespace

auto standard_bindings(CatalogBuilder& builder, CatalogMode mode) noexcept -> void {
    if (mode == CatalogMode::ProjectQuery) {
        builder.add(query_registrations);
    } else {
        builder.add(standard_registrations);
    }
}

auto standard_catalog(CatalogMode mode) noexcept -> Catalog {
    auto builder = CatalogBuilder();
    standard_bindings(builder, mode);
    return std::move(builder).finish(mode);
}

auto result_types() noexcept -> ResultTypes {
    return ResultTypes();
}

auto arguments() noexcept -> Arguments {
    return Arguments();
}

auto empty() noexcept -> Object {
    return Object();
}

auto integer(std::uint64_t bits, std::size_t width, bool is_signed) noexcept -> Object {
#define CARVEN_EVALUATION_BOX_INTEGER(Width, Signed, T)                                            \
    if (width == Width && is_signed == Signed) {                                                   \
        return Object::own(static_cast<T>(bits));                                                  \
    }
    CARVEN_EVALUATION_BOX_INTEGER(8, true, std::int8_t);
    CARVEN_EVALUATION_BOX_INTEGER(8, false, std::uint8_t);
    CARVEN_EVALUATION_BOX_INTEGER(16, true, std::int16_t);
    CARVEN_EVALUATION_BOX_INTEGER(16, false, std::uint16_t);
    CARVEN_EVALUATION_BOX_INTEGER(32, true, std::int32_t);
    CARVEN_EVALUATION_BOX_INTEGER(32, false, std::uint32_t);
    CARVEN_EVALUATION_BOX_INTEGER(64, true, std::int64_t);
    CARVEN_EVALUATION_BOX_INTEGER(64, false, std::uint64_t);
#undef CARVEN_EVALUATION_BOX_INTEGER
    return {};
}

auto size(std::uint64_t bits) noexcept -> Object {
    return Object::own(static_cast<std::size_t>(bits));
}

auto signed_size(std::uint64_t bits) noexcept -> Object {
    return Object::own(static_cast<std::ptrdiff_t>(bits));
}

auto boolean(bool value) noexcept -> Object {
    return Object::own(value);
}

auto real(double value) noexcept -> Object {
    return Object::own(value);
}

auto real32(float value) noexcept -> Object {
    return Object::own(value);
}

auto text(String value) noexcept -> Object {
    return Object::own(std::move(value));
}

auto bytes(Vector<std::uint8_t> value) noexcept -> Object {
    return Object::own(std::move(value));
}

auto texts(Vector<String> value) noexcept -> Object {
    return Object::own(std::move(value));
}

} // namespace carven::evaluation::native
