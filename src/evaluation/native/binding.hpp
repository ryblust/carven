#pragma once

#include "completion.hpp"
#include "shape.hpp"

#include <carven/runtime/execution/execution.hpp>
#include <carven/runtime/value/outcome.hpp>
#include <carven/runtime/value/tuple.hpp>
#include <carven/runtime/value/void.hpp>

#include <array>
#include <cassert>
#include <cstddef>
#include <functional>
#include <optional>
#include <span>
#include <tuple>
#include <type_traits>
#include <utility>

namespace carven {
template<auto>
struct contract;
}

namespace carven::evaluation::native {

using carven::runtime::Slice;
using carven::runtime::String;
using carven::runtime::Vector;
using carven::standard::native::Payload;
using carven::standard::native::sum_work;

namespace detail {

constexpr auto read_access = std::uint8_t(0);
constexpr auto write_access = std::uint8_t(1);
constexpr auto take_access = std::uint8_t(2);

template<typename T>
constexpr auto carrier_supported = []() consteval {
    if constexpr (!Payload<T>::supported) {
        return false;
    } else {
        constexpr auto scalar = std::same_as<T, bool>
            || std::same_as<T, float>
            || std::same_as<T, double>
            || std::same_as<T, std::int8_t>
            || std::same_as<T, std::uint8_t>
            || std::same_as<T, std::int16_t>
            || std::same_as<T, std::uint16_t>
            || std::same_as<T, std::int32_t>
            || std::same_as<T, std::uint32_t>
            || std::same_as<T, std::int64_t>
            || std::same_as<T, std::uint64_t>
            || std::same_as<T, std::ptrdiff_t>
            || std::same_as<T, std::size_t>;
        return (!std::is_arithmetic_v<T> || scalar)
            && std::is_nothrow_copy_constructible_v<T>
            && std::is_nothrow_move_constructible_v<T>
            && std::is_nothrow_destructible_v<T>;
    }
}();

template<typename T>
constexpr auto supported_parameter = []() consteval {
    using Value = std::remove_cvref_t<T>;
    constexpr auto view = std::same_as<Value, std::string_view>
        || std::same_as<Value, Slice<std::uint8_t>>
        || std::same_as<Value, Slice<String>>;
    if constexpr (view && std::is_reference_v<T> && !std::is_const_v<std::remove_reference_t<T>>) {
        return false;
    }
    return view || carrier_supported<Value>;
}();

template<typename T, bool AllowBytes = false>
struct TupleResult {
    static constexpr auto supported = false;
};

template<bool AllowBytes, typename... T>
struct TupleResult<carven::runtime::Tuple<T...>, AllowBytes> {
    static constexpr auto supported = sizeof...(T) != 0
        && ((carrier_supported<T>
             && (!Payload<T>::variable || (AllowBytes && std::same_as<T, Vector<std::uint8_t>>)))
            && ...);

    static auto carrier() noexcept -> CarrierType {
        static const std::array<CarrierType, sizeof...(T)> types {carrier_type<T>()...};
        return {nullptr, tuple_kind, 0, false, types.data(), types.size()};
    }

    template<typename Work = carven::standard::native::FreshResult>
    static auto complete(carven::runtime::Tuple<T...>&& value) noexcept -> Completion {
        auto elements = std::vector<Object>();
        auto work = std::size_t(0);
        elements.reserve(sizeof...(T));
        auto append = [&]<typename Leaf>(Leaf& leaf) noexcept {
            work = sum_work(work, Work::measure(leaf));
            elements.push_back(Object::own(std::move(leaf)));
        };
        [&]<std::size_t... I>(std::index_sequence<I...>) noexcept {
            (append(carven::runtime::tuple_get<I>(value)), ...);
        }(std::index_sequence_for<T...>());
        return Completion(std::move(elements), work);
    }
};

template<typename T>
constexpr auto supported_result = []() consteval {
    if constexpr (std::is_void_v<T>) {
        return true;
    } else if constexpr (std::is_reference_v<T>) {
        return false;
    } else {
        return carrier_supported<T> || TupleResult<T>::supported;
    }
}();

template<typename R>
constexpr auto result_has_work = []() consteval {
    if constexpr (std::is_void_v<R> || TupleResult<R>::supported) {
        return false;
    } else {
        return Payload<R>::variable;
    }
}();

template<typename R>
auto result_carrier() noexcept -> CarrierType {
    if constexpr (TupleResult<R>::supported) {
        return TupleResult<R>::carrier();
    } else {
        return carrier_type<R>();
    }
}

template<auto Operation, typename Work = carven::standard::native::OperationWork<Operation>>
auto complete_void() noexcept -> Completion {
    auto work = std::size_t(0);
    if constexpr (Work::known) {
        work = Work::measure(carven::runtime::Void {});
    }
    return Completion(Object(), work);
}

template<
    auto Operation,
    typename Work = carven::standard::native::OperationWork<Operation>,
    typename R>
auto complete_result(R&& value) noexcept -> Completion {
    if constexpr (TupleResult<R>::supported) {
        return TupleResult<R>::complete(std::forward<R>(value));
    } else {
        const auto work = Work::measure(value);
        return Completion(Object::own(std::forward<R>(value)), work);
    }
}

template<typename R>
struct OutcomeResult {
    static constexpr auto supported = false;
};

template<typename R, typename... E>
struct OutcomeResult<carven::runtime::Outcome<R, E...>> {
    using Outcome = carven::runtime::Outcome<R, E...>;

    static constexpr auto supported = sizeof...(E) != 0
        && supported_result<R>
        && (((source_record<E> || source_enum<E> || source_numeric<E>) && carrier_supported<E>)
            && ...);
    static constexpr auto variable = result_has_work<R> || (Payload<E>::variable || ...);

    static auto carrier() noexcept -> CarrierType { return result_carrier<R>(); }

    static auto failures() noexcept -> std::span<const CarrierType> {
        static const std::array<CarrierType, sizeof...(E)> shapes {carrier_type<E>()...};
        return shapes;
    }

    template<auto Operation, typename Work = carven::standard::native::OperationWork<Operation>>
    static auto complete(Outcome&& value) noexcept -> Completion {
        if (auto* success = value.success_if()) {
            if constexpr (std::is_void_v<R>) {
                return complete_void<Operation, Work>();
            } else {
                return complete_result<Operation, Work>(std::move(success->value));
            }
        }

        auto completion = Completion::stopped();
        auto index = std::size_t(0);
        const auto visit = [&]<typename Failure>() noexcept {
            if (auto* failure = value.template failure_if<Failure>()) {
                const auto work = Work::measure(*failure);
                completion = Completion::failure(Object::own(std::move(*failure)), work, index);
                return true;
            }
            ++index;
            return false;
        };
        if (!value.is_stopped()) {
            const auto matched = (visit.template operator()<E>() || ...);
            assert(matched);
            (void)matched;
        }
        return completion;
    }
};

template<typename Parameter>
auto matches(const Argument& argument) noexcept -> bool {
    using Value = std::remove_cvref_t<Parameter>;
    if (!argument.object.alive()) {
        return false;
    }
    if constexpr (std::is_lvalue_reference_v<Parameter>
                  && !std::is_const_v<std::remove_reference_t<Parameter>>) {
        if (!argument.native || argument.access != write_access) {
            return false;
        }
    } else if (argument.access == write_access) {
        return false;
    }
    if constexpr (std::is_rvalue_reference_v<Parameter>) {
        if (argument.access != take_access) {
            return false;
        }
    }
    if constexpr (std::same_as<Value, std::string_view>) {
        return argument.object.get<String>() != nullptr;
    } else if constexpr (std::same_as<Value, Slice<std::uint8_t>>) {
        return argument.object.get<Vector<std::uint8_t>>() != nullptr;
    } else if constexpr (std::same_as<Value, Slice<String>>) {
        return argument.object.get<Vector<String>>() != nullptr;
    } else {
        return argument.object.get<Value>() != nullptr;
    }
}

template<typename Parameter, typename Contract, std::size_t I>
auto matches_input(const Arguments& arguments) noexcept -> bool {
    const auto& argument = arguments.at(I);

    using Value = std::remove_cvref_t<Parameter>;
    constexpr auto constructible = (source_record<Value> && std::is_aggregate_v<Value>)
        || source_enum<Value>
        || source_numeric<Value>;
    constexpr auto borrow = !std::is_reference_v<Parameter>
        || (std::is_lvalue_reference_v<Parameter>
            && std::is_const_v<std::remove_reference_t<Parameter>>);
    if constexpr (constructible && borrow) {
        if (const auto* proof = arguments.source_at(I)) {
            if constexpr (std::is_void_v<Contract>) {
                if (proof->requires_contract()) return false;
            } else {
                constexpr auto access = Contract::parameter_accesses[I];
                if constexpr (access != decltype(access)::Read) return false;
            }
            return argument.access == read_access && proof->matches_source(carrier_type<Value>());
        }
    }
    return matches<Parameter>(argument);
}

template<typename Parameter>
auto argument_work(const Argument& argument) noexcept -> std::size_t {
    if constexpr (std::is_reference_v<Parameter>
                  || std::same_as<Parameter, std::string_view>
                  || std::same_as<Parameter, Slice<std::uint8_t>>
                  || std::same_as<Parameter, Slice<String>>) {
        return 0;
    } else {
        return argument.access == read_access ? argument.object.clone_work() : 0;
    }
}

template<typename Parameter>
decltype(auto) argument(const Argument& input) noexcept {
    using Value = std::remove_cvref_t<Parameter>;
    if constexpr (std::same_as<Value, std::string_view>) {
        return input.object.get<String>()->as_str();
    } else if constexpr (std::same_as<Value, Slice<std::uint8_t>>) {
        return carven::runtime::slice(*input.object.get<Vector<std::uint8_t>>());
    } else if constexpr (std::same_as<Value, Slice<String>>) {
        return carven::runtime::slice(*input.object.get<Vector<String>>());
    } else if constexpr (std::is_reference_v<Parameter>) {
        return static_cast<Parameter>(*input.object.get<Value>());
    } else {
        if (input.access == take_access) {
            return Value(std::move(*input.object.get<Value>()));
        }
        return Value(*input.object.get<Value>());
    }
}

template<typename Signature>
struct Function {
    static constexpr auto supported = false;
    template<auto Operation, typename Work = carven::standard::native::OperationWork<Operation>>
    static constexpr auto resource_supported = false;
};

template<typename R, typename... P>
struct Function<R (*)(P...) noexcept> {
    using Outcome = OutcomeResult<R>;
    static constexpr auto has_failures = Outcome::supported;
    static constexpr auto supported =
        (supported_result<R> || has_failures) && (supported_parameter<P> && ...);

    template<auto Operation, typename Work = carven::standard::native::OperationWork<Operation>>
    static constexpr auto resource_supported = []() consteval {
        if constexpr (!supported) {
            return false;
        } else {
            constexpr auto payload_inputs = (Payload<std::remove_cvref_t<P>>::variable || ...);
            constexpr auto explicit_work = Work::known;
            if constexpr (has_failures) {
                return (!Outcome::variable && !payload_inputs) || explicit_work;
            } else if constexpr (TupleResult<R>::supported) {
                return !payload_inputs && !explicit_work;
            } else {
                return (!result_has_work<R> && !payload_inputs) || explicit_work;
            }
        }
    }();

    template<typename Contract = void, std::size_t... I>
    static auto matches(const Arguments& arguments, std::index_sequence<I...>) noexcept -> bool {
        return arguments.size() == sizeof...(P)
            && (detail::matches_input<P, Contract, I>(arguments) && ...);
    }

    static constexpr auto has_sources =
        ((source_record<std::remove_cvref_t<P>>
          || source_enum<std::remove_cvref_t<P>>
          || source_numeric<std::remove_cvref_t<P>>)
         || ...);

    static auto parameter(std::size_t index) noexcept -> CarrierType {
        static const std::array<CarrierType, sizeof...(P)> types {
            carrier_type<std::remove_cvref_t<P>>()...
        };
        return index < types.size() ? types[index] : CarrierType {};
    }

    template<std::size_t... I>
    static auto inputs_ready(const Arguments& arguments, std::index_sequence<I...>) noexcept
        -> bool {
        return arguments.size() == sizeof...(P) && (detail::matches<P>(arguments.at(I)) && ...);
    }

    template<std::size_t... I>
    static auto work(const Arguments& arguments, std::index_sequence<I...>) noexcept
        -> std::size_t {
        auto result = std::size_t(0);
        ((result = sum_work(result, argument_work<P>(arguments.at(I)))), ...);
        return result;
    }

    template<
        auto Operation,
        typename Work = carven::standard::native::OperationWork<Operation>,
        std::size_t... I>
    static auto invoke(const Arguments& arguments, std::index_sequence<I...>) noexcept
        -> Completion {
        if constexpr (requires {
                          Work::invoke(
                              Operation,
                              arguments.construction_allowance(),
                              argument<P>(arguments.at(I))...
                          );
                      }) {
            return Work::invoke(
                Operation,
                arguments.construction_allowance(),
                argument<P>(arguments.at(I))...
            );
        } else if constexpr (std::is_void_v<R>) {
            std::invoke(Operation, argument<P>(arguments.at(I))...);
            return complete_void<Operation, Work>();
        } else {
            auto value = std::invoke(Operation, argument<P>(arguments.at(I))...);
            if constexpr (has_failures) {
                return Outcome::template complete<Operation, Work>(std::move(value));
            } else {
                return complete_result<Operation, Work>(std::move(value));
            }
        }
    }

    static auto carrier() noexcept -> CarrierType {
        if constexpr (has_failures) {
            return Outcome::carrier();
        } else {
            return result_carrier<R>();
        }
    }

    static auto failures() noexcept -> std::span<const CarrierType> {
        if constexpr (has_failures) {
            return Outcome::failures();
        } else {
            return {};
        }
    }

    using Indices = std::index_sequence_for<P...>;
};

template<typename Signature>
struct Method {
    static constexpr auto supported = false;
    using Call = Function<void (*)() noexcept>;
};

template<typename R, typename C, typename... P>
struct Method<R (C::*)(P...) noexcept> {
    using Call = Function<R (*)(C&, P...) noexcept>;
    static constexpr auto supported =
        carrier_supported<C> && Call::supported && !Call::has_failures;
};

template<typename R, typename C, typename... P>
struct Method<R (C::*)(P...) const noexcept> {
    using Call = Function<R (*)(const C&, P...) noexcept>;
    static constexpr auto supported =
        carrier_supported<C> && Call::supported && !Call::has_failures;
};

template<typename Signature>
struct Field;

template<typename M, typename C>
struct Field<M C::*> {
    using Owner = C;
    using Member = M;
    static constexpr auto supported = carrier_supported<C> && carrier_supported<M>;
};

} // namespace detail

struct Entry final {
    std::uint8_t kind;
    String name;
    bool static_execution;
    bool environment_effects;
    bool supported;
    CarrierType result;
    bool (*matches)(const Arguments&, std::uint8_t, std::size_t, bool) noexcept;
    std::size_t (*input_work)(const Arguments&) noexcept;

    union {
        Completion (*invoke)(const void*, const Arguments&) noexcept;
        Pending (*construct)(const Arguments&) noexcept;
    } call;

    CarrierType (*parameter)(std::size_t) noexcept = nullptr;
    bool (*inputs_ready)(const Arguments&) noexcept = nullptr;
    std::span<const CarrierType> failures {};
    std::shared_ptr<const void> context {};
    String source_signature {};
    const Provider* provider = nullptr;
    bool telemetry_only = false;
};

namespace detail {

// Type-dependent callbacks and carrier shapes are shared by every catalog
// that admits this binding. A null result getter denotes an unsupported entry.
struct BindingAdapter final {
    std::uint8_t kind;
    CarrierType (*result)() noexcept = nullptr;
    decltype(Entry::matches) matches = nullptr;
    decltype(Entry::input_work) input_work = nullptr;
    decltype(Entry::call) call {.invoke = nullptr};
    decltype(Entry::parameter) parameter = nullptr;
    decltype(Entry::inputs_ready) inputs_ready = nullptr;
    std::span<const CarrierType> (*failures)() noexcept = nullptr;
};

template<typename Call, auto Operation, typename Work, typename Contract = void>
constexpr auto callable_adapter(std::uint8_t kind) noexcept -> BindingAdapter {
    return {
        .kind = kind,
        .result = &Call::carrier,
        .matches =
            [](const Arguments& args, std::uint8_t, std::size_t, bool) noexcept {
                return Call::template matches<Contract>(args, typename Call::Indices {});
            },
        .input_work = [](
                          const Arguments& args
                      ) noexcept { return Call::work(args, typename Call::Indices {}); },
        .call = {.invoke = [](const void*, const Arguments& args) noexcept {
            return Call::template invoke<Operation, Work>(args, typename Call::Indices {});
        }},
    };
}

template<auto Operation, typename Work, typename Contract = void>
inline constexpr auto operation_adapter = []() constexpr noexcept -> BindingAdapter {
    using Pointer = decltype(Operation);
    if constexpr (std::is_member_function_pointer_v<Pointer>) {
        using Traits = Method<Pointer>;
        using Call = typename Traits::Call;
        if constexpr (Traits::supported && Call::template resource_supported<Operation, Work>) {
            return callable_adapter<Call, Operation, Work>(1);
        } else {
            return {.kind = 1};
        }
    } else if constexpr (std::is_member_object_pointer_v<Pointer>) {
        using Traits = Field<Pointer>;
        if constexpr (Traits::supported) {
            using Owner = typename Traits::Owner;
            using Value = typename Traits::Member;
            return {
                .kind = 2,
                .result = &carrier_type<Value>,
                .matches =
                    [](const Arguments& args, std::uint8_t, std::size_t, bool) noexcept {
                        return args.size() == 1 && matches<const Owner&>(args.at(0));
                    },
                .input_work = [](const Arguments&) noexcept { return std::size_t(0); },
                .call = {.invoke = [](const void*, const Arguments& args) noexcept {
                    const auto& value = (*args.at(0).object.get<Owner>()).*Operation;
                    return Completion(Object::own(value), Payload<Value>::clone(value));
                }},
            };
        } else {
            return {.kind = 2};
        }
    } else {
        using Call = Function<Pointer>;
        if constexpr (Call::supported && Call::template resource_supported<Operation, Work>) {
            auto binding = callable_adapter<Call, Operation, Work, Contract>(0);
            if constexpr (Call::has_failures) {
                binding.failures = &Call::failures;
            }
            if constexpr (Call::has_sources) {
                binding.parameter = &Call::parameter;
                binding.inputs_ready = [](const Arguments& args) noexcept {
                    return Call::inputs_ready(args, typename Call::Indices {});
                };
            }
            return binding;
        } else {
            return {.kind = 0};
        }
    }
}();

template<typename R, typename Work = carven::standard::native::FreshResult>
class ColdAction final : public Pending::Action {
    using Operation = carven::runtime::execution::AsyncOperation<R>;
    std::optional<Operation> operation;
    std::optional<carven::runtime::execution::Root<R>> root;

public:
    explicit ColdAction(Operation value) noexcept
        : operation(std::move(value)) {}

    auto advance() noexcept -> Pending::Progress override {
        if (operation) {
            root.emplace(std::move(*operation));
            operation.reset();
        }
        return root ? root->advance() : Pending::Progress::Complete;
    }

    auto external_wakeup() const noexcept -> bool override {
        return root && root->external_wakeup();
    }

    auto wait(std::optional<std::int64_t> deadline) noexcept -> bool override {
        return root && root->wait(deadline);
    }

    auto cancel() noexcept -> void override {
        operation.reset();
        if (root) {
            root->cancel();
        }
    }

    auto take_completion(std::size_t) noexcept -> Completion override {
        if (!root) {
            return Completion::stopped();
        }
        auto completed = root->take_completion();
        root.reset();
        auto* result = completed.success_if();
        if (result == nullptr) {
            return Completion::stopped();
        }
        if constexpr (std::is_void_v<R>) {
            return Completion(Object(), 0);
        } else if constexpr (std::is_arithmetic_v<R>) {
            return Completion(Object::own(std::move(result->value)), 0);
        } else {
            return TupleResult<R, true>::template complete<Work>(std::move(result->value));
        }
    }
};

template<typename Signature>
struct ColdFactory {
    static constexpr auto supported = false;
};

template<typename R, typename... P>
struct ColdFactory<carven::runtime::execution::AsyncOperation<R> (*)(P...) noexcept> {
    using Result = TupleResult<R, true>;

    template<typename Parameter>
    static constexpr auto access =
        std::same_as<Parameter, Vector<std::uint8_t>> ? take_access : read_access;

    static constexpr auto supported =
        (Result::supported || (std::is_arithmetic_v<R> && carrier_supported<R>))
        && ((!std::is_reference_v<P>
             && carrier_supported<P>
             && (!Payload<P>::variable || access<P> == take_access))
            && ...);
    using Indices = std::index_sequence_for<P...>;
    using Inputs = Function<void (*)(P...) noexcept>;

    static auto carrier() noexcept -> CarrierType {
        if constexpr (Result::supported) {
            return Result::carrier();
        } else {
            return carrier_type<R>();
        }
    }

    template<std::size_t... I>
    static auto matches(const Arguments& args, std::index_sequence<I...>) noexcept -> bool {
        return args.size() == sizeof...(P)
            && ((args.at(I).access == access<P> && detail::matches<P>(args.at(I))) && ...);
    }

    template<auto Operation, std::size_t... I>
    static auto construct(const Arguments& args, std::index_sequence<I...>) noexcept -> Pending {
        using Work = carven::standard::native::OperationWork<Operation>;
        using Action = std::conditional_t<Work::known, ColdAction<R, Work>, ColdAction<R>>;
        return Pending(std::make_shared<Action>(std::invoke(Operation, argument<P>(args.at(I))...)));
    }
};

template<auto Operation>
inline constexpr auto cold_adapter = []() constexpr noexcept -> BindingAdapter {
    using Factory = ColdFactory<decltype(Operation)>;
    static_assert(Factory::supported);
    using Inputs = typename Factory::Inputs;
    return {
        .kind = cold_kind,
        .result = &Factory::carrier,
        .matches =
            [](const Arguments& args, std::uint8_t, std::size_t, bool) noexcept {
                return Factory::matches(args, typename Factory::Indices {});
            },
        .input_work = [](
                          const Arguments& args
                      ) noexcept { return Inputs::work(args, typename Factory::Indices {}); },
        .call = {.construct = [](const Arguments& args) noexcept {
            return Factory::template construct<Operation>(args, typename Factory::Indices {});
        }},
    };
}();

template<typename From, typename To>
inline constexpr auto conversion_adapter = []() constexpr noexcept -> BindingAdapter {
    if constexpr (carrier_supported<From>
                  && carrier_supported<To>
                  && std::is_nothrow_constructible_v<To, const From&>) {
        return {
            .kind = 3,
            .result = &carrier_type<To>,
            .matches =
                [](const Arguments& args, std::uint8_t, std::size_t, bool) noexcept {
                    return args.size() == 1 && matches<const From&>(args.at(0));
                },
            .input_work =
                [](const Arguments& args) noexcept { return args.at(0).object.clone_work(); },
            .call = {.invoke = [](const void*, const Arguments& args) noexcept {
                auto value = To(*args.at(0).object.get<From>());
                return Completion(Object::own(std::move(value)), 0);
            }},
        };
    } else {
        return {.kind = 3};
    }
}();

} // namespace detail

struct Registration final {
    std::string_view name;
    const detail::BindingAdapter* adapter;
    bool static_execution;
    bool effects;
    bool telemetry_only = false;
};

template<auto Operation, typename Work = carven::standard::native::OperationWork<Operation>>
constexpr auto operation_binding(
    std::string_view name,
    bool effects,
    bool static_execution,
    bool telemetry_only = false
) noexcept -> Registration {
    if constexpr (detail::ColdFactory<decltype(Operation)>::supported) {
        namespace native = carven::standard::native;
        constexpr auto local = native::wake_source<Operation> == native::WakeSource::Local;
        return {name, &detail::cold_adapter<Operation>, local && static_execution && !effects, effects};
    } else {
        return {
            name,
            &detail::operation_adapter<Operation, Work>,
            static_execution,
            effects,
            telemetry_only
        };
    }
}

template<typename From, typename To>
constexpr auto conversion_binding(std::string_view name) noexcept -> Registration {
    return {name, &detail::conversion_adapter<From, To>, true, false};
}

class CatalogBuilder final {
    std::vector<Entry> entries;

    auto add(const Registration& registration) noexcept -> void { add({&registration, 1}); }

public:
    auto add(std::span<const Registration> registrations) noexcept -> void;

    template<auto Operation, typename Work = carven::standard::native::OperationWork<Operation>>
    auto operation(
        std::string_view name,
        bool environment_effects,
        bool static_execution,
        bool telemetry_only = false
    ) noexcept -> void {
        add(operation_binding<Operation, Work>(
            name,
            environment_effects,
            static_execution,
            telemetry_only
        ));
    }

    template<auto Function, typename Work>
    auto generated() noexcept -> void {
        using Contract = ::carven::contract<Function>;
        add(Registration {
            Contract::binding_name,
            &detail::operation_adapter<Function, Work, Contract>,
            false,
            true
        });
    }

    template<typename From, typename To>
    auto conversion(std::string_view name) noexcept -> void {
        add(conversion_binding<From, To>(name));
    }

    // An immutable observation belongs to one evaluation, including its static roots.
    auto value(std::string_view name, CarrierType type, Object value) noexcept -> void {
        auto& entry = entries.emplace_back(
            Entry {
                0,
                String::from_str(name),
                true,
                true,
                true,
                type,
                [](const Arguments& args, std::uint8_t, std::size_t, bool) noexcept {
                    return args.size() == 0;
                },
                [](const Arguments&) noexcept { return std::size_t(0); },
                {[](const void* context, const Arguments&) noexcept {
                    const auto& value = *static_cast<const Object*>(context);
                    return Completion(value.clone(), value.clone_work());
                }}
            }
        );
        entry.context = std::make_shared<const Object>(std::move(value));
    }

    auto finish(CatalogMode mode = CatalogMode::Standard) && noexcept -> Catalog {
        return Catalog(std::move(entries), mode);
    }
};

auto standard_bindings(CatalogBuilder& builder, CatalogMode mode = CatalogMode::Standard) noexcept
    -> void;

} // namespace carven::evaluation::native
