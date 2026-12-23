#pragma once

#include <carven/runtime/value/storage.hpp>

#include <concepts>
#include <exception>
#include <memory>
#include <optional>
#include <type_traits>
#include <utility>
#include <variant>

namespace carven::runtime {

template<typename Result, typename... Failures>
class Outcome;

namespace execution {

template<typename Result, typename... Failures>
class Completion;

} // namespace execution

// Exact type queries shared by outcome construction and callable adaptation.
// References and cv-qualified types do not match Outcome specializations.
template<typename Value>
struct OutcomeTraits final {
    static constexpr auto is_outcome = false;
};

template<typename Value, typename... Failures>
struct OutcomeTraits<Outcome<Value, Failures...>> final {
    static constexpr auto is_outcome = true;
    using Result = Value;
};

namespace detail {

struct Stopped final {};

// Only for emitted direct calls with snapshot arguments and an indirect
// payload. Evaluate the source function before allocating the failure box.
template<auto Function>
struct FailureFactory;

template<typename Failure, typename... Inputs, Failure (*Function)(Inputs...) noexcept>
struct FailureFactory<Function> final {
    static auto make(Inputs... inputs) noexcept -> Payload<Failure, false> {
        return Payload<Failure, false>(std::in_place, Function(std::forward<Inputs>(inputs)...));
    }
};

template<typename Carrier>
class FailureReceiver;

template<typename Needle, typename... Haystack>
concept ContainsExact = (std::same_as<Needle, Haystack> || ...);

template<typename... Types>
struct UniqueTypes final : std::true_type {};

template<typename First, typename... Rest>
struct UniqueTypes<First, Rest...> final
    : std::bool_constant<(!ContainsExact<First, Rest...>) && UniqueTypes<Rest...>::value> {};

template<typename Source, typename Destination>
struct StrictOutcomeSubset final : std::false_type {};

template<
    typename SourceResult,
    typename... SourceFailures,
    typename DestinationResult,
    typename... DestinationFailures>
struct StrictOutcomeSubset<
    Outcome<SourceResult, SourceFailures...>,
    Outcome<DestinationResult, DestinationFailures...>>
    final : std::bool_constant<
                std::same_as<SourceResult, DestinationResult>
                && (sizeof...(SourceFailures) < sizeof...(DestinationFailures))
                && (ContainsExact<SourceFailures, DestinationFailures...> && ...)> {};

} // namespace detail

// Widening preserves the result type and strictly adds admitted failure types.
// Source and destination are matched without removing references or cv-qualifiers.
template<typename Source, typename Destination>
concept OutcomeWidening = detail::StrictOutcomeSubset<Source, Destination>::value;

template<typename Result, typename... Failures>
class Outcome final {
    static_assert(detail::UniqueTypes<Failures...>::value, "Outcome failure types must be unique");

public:
    using Success = detail::SuccessState<Result>;

private:
    using SuccessPayload = detail::SuccessPayload<Result>;

    template<typename Failure>
    using FailurePayload = detail::Payload<Failure, detail::InlineValue<Failure>::value>;

    struct Empty final {};

    using State = std::variant<SuccessPayload, FailurePayload<Failures>..., detail::Stopped, Empty>;

    template<typename, typename...>
    friend class Outcome;

    template<typename, typename...>
    friend class execution::Completion;

    template<typename>
    friend class detail::FailureReceiver;

    template<typename>
    friend class SuccessBinding;

    template<typename Factory>
    constexpr explicit Outcome(std::in_place_type_t<Success>, Factory&& factory) noexcept
        : state(
              std::in_place_type<SuccessPayload>,
              std::in_place,
              std::in_place,
              std::forward<Factory>(factory)
          ) {}

    constexpr explicit Outcome(std::in_place_type_t<Success>) noexcept
        : state(std::in_place_type<SuccessPayload>, std::in_place) {}

    constexpr explicit Outcome(detail::Stopped) noexcept
        : state(std::in_place_type<detail::Stopped>) {}

    template<typename Failure, typename Value>
    constexpr explicit Outcome(std::in_place_type_t<Failure>, Value&& value) noexcept
        : state(
              std::in_place_type<FailurePayload<Failure>>,
              std::in_place,
              std::forward<Value>(value)
          ) {}

    template<typename Source>
    static constexpr auto adopt_state(Source& source) noexcept -> State {
        auto result = std::visit(
            []<typename Alternative>(Alternative& alternative) noexcept -> State {
                if constexpr (std::same_as<Alternative, detail::Stopped>) {
                    return State(std::in_place_type<detail::Stopped>);
                } else if constexpr (std::same_as<Alternative, typename Source::Empty>) {
                    std::terminate();
                } else {
                    return State(std::in_place_type<Alternative>, std::move(alternative));
                }
            },
            source.state
        );
        source.state.template emplace<typename Source::Empty>();
        return result;
    }

    template<typename Value, bool Inline>
    constexpr explicit Outcome(detail::Payload<Value, Inline>&& payload) noexcept
        : state(std::in_place_type<detail::Payload<Value, Inline>>, std::move(payload)) {}

public:
    Outcome() = delete;
    Outcome(const Outcome&) = delete;

    constexpr Outcome(Outcome&&) noexcept = default;

    template<typename SourceResult, typename... SourceFailures>
        requires OutcomeWidening<
            Outcome<SourceResult, SourceFailures...>,
            Outcome<Result, Failures...>>
    constexpr Outcome(Outcome<SourceResult, SourceFailures...>&& source) noexcept
        : state(adopt_state(source)) {}

    constexpr ~Outcome() = default;

    auto operator=(const Outcome&) -> Outcome& = delete;
    auto operator=(Outcome&&) -> Outcome& = delete;

    template<typename Factory>
        requires (!std::is_void_v<Result>) && std::same_as<std::invoke_result_t<Factory>, Result>
    static constexpr auto success_from(Factory&& factory) noexcept -> Outcome {
        return Outcome(std::in_place_type<Success>, std::forward<Factory>(factory));
    }

    static constexpr auto success() noexcept -> Outcome
        requires std::is_void_v<Result>
    {
        return Outcome(std::in_place_type<Success>);
    }

    static constexpr auto stopped() noexcept -> Outcome { return Outcome(detail::Stopped {}); }

    template<typename Factory>
        requires std::same_as<std::invoke_result_t<Factory>, Outcome>
        || OutcomeWidening<std::invoke_result_t<Factory>, Outcome>
        || (!OutcomeTraits<std::remove_cvref_t<std::invoke_result_t<Factory>>>::is_outcome
            && (!std::is_void_v<Result> || std::is_void_v<std::invoke_result_t<Factory>>))
    static constexpr auto invoke(Factory&& factory) noexcept -> Outcome {
        using Source = std::invoke_result_t<Factory>;
        if constexpr (std::same_as<Source, Outcome> || OutcomeWidening<Source, Outcome>) {
            return std::forward<Factory>(factory)();
        } else if constexpr (std::is_void_v<Result>) {
            std::forward<Factory>(factory)();
            return success();
        } else {
            return success_from([&]() noexcept -> Result {
                return std::forward<Factory>(factory)();
            });
        }
    }

    constexpr auto is_stopped() const noexcept -> bool {
        return std::holds_alternative<detail::Stopped>(state);
    }

    // A trivially copied result needs no in-place factory.
    template<typename Value = Result>
        requires std::same_as<Value, Result>
        && (!std::is_void_v<Value>)
        && detail::trivially_copied_and_destroyed<Value>
    static constexpr auto success(std::type_identity_t<Value> value) noexcept -> Outcome {
        return Outcome(std::in_place_type<Success>, [&]() noexcept -> Result { return value; });
    }

    template<typename Value>
        requires detail::ContainsExact<std::remove_cvref_t<Value>, Failures...>
        && std::is_constructible_v<std::remove_cvref_t<Value>, Value&&>
    static constexpr auto failure(Value&& value) noexcept -> Outcome {
        using Failure = std::remove_cvref_t<Value>;
        return Outcome(std::in_place_type<Failure>, std::forward<Value>(value));
    }

    template<typename Failure>
        requires detail::ContainsExact<Failure, Failures...>
        && (!detail::InlineValue<Failure>::value)
    static constexpr auto failure(detail::Payload<Failure, false>&& box) noexcept -> Outcome {
        return Outcome(std::move(box));
    }

    template<typename Source>
        requires std::same_as<typename std::remove_cvref_t<Source>::Success, Success>
        && (!std::is_lvalue_reference_v<Source>)
        && (!std::is_const_v<std::remove_reference_t<Source>>)
    // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward): Consume the payload, then clear the same source carrier.
    static constexpr auto adopt_success(Source&& source) noexcept -> Outcome {
        auto* payload = std::get_if<SuccessPayload>(std::addressof(source.state));
        if (payload == nullptr) {
            std::terminate();
        }
        auto result = Outcome(std::move(*payload));
        source.state.template emplace<typename std::remove_cvref_t<Source>::Empty>();
        return result;
    }

    constexpr auto success_if() & noexcept -> Success* {
        auto* payload = std::get_if<SuccessPayload>(std::addressof(state));
        return payload == nullptr ? nullptr : payload->get();
    }

    constexpr auto success_if() const& noexcept -> const Success* {
        const auto* payload = std::get_if<SuccessPayload>(std::addressof(state));
        return payload == nullptr ? nullptr : payload->get();
    }

    // Used when the producer and the transfer of its fresh failure are source-owned.
    template<typename Failure>
        requires detail::ContainsExact<Failure, Failures...>
        && (!detail::InlineValue<Failure>::value)
    constexpr auto failure_box_if() & noexcept -> FailurePayload<Failure>* {
        auto* box = std::get_if<FailurePayload<Failure>>(std::addressof(state));
        return box != nullptr && box->get() != nullptr ? box : nullptr;
    }

    template<typename Failure>
        requires detail::ContainsExact<Failure, Failures...>
    constexpr auto failure_if() & noexcept -> Failure* {
        auto* payload = std::get_if<FailurePayload<Failure>>(std::addressof(state));
        return payload == nullptr ? nullptr : payload->get();
    }

    template<typename Failure>
        requires detail::ContainsExact<Failure, Failures...>
    constexpr auto failure_if() const& noexcept -> const Failure* {
        const auto* payload = std::get_if<FailurePayload<Failure>>(std::addressof(state));
        return payload == nullptr ? nullptr : payload->get();
    }

private:
    State state;
};

namespace detail {

// Restricted to the failure and empty states of a protected scope.
template<typename... Failures>
class FailureReceiver<Outcome<void, Failures...>> final {
    using Carrier = Outcome<void, Failures...>;
    using Empty = typename Carrier::Empty;
    template<typename Failure>
    using Payload = typename Carrier::template FailurePayload<Failure>;

    typename Carrier::State state {std::in_place_type<Empty>};

public:
    constexpr explicit operator bool() const noexcept {
        return !std::holds_alternative<Empty>(state);
    }

    template<typename Value>
        requires ContainsExact<std::remove_cvref_t<Value>, Failures...>
        && std::is_constructible_v<std::remove_cvref_t<Value>, Value&&>
    constexpr auto emplace(Value&& value) & noexcept -> void {
        using Failure = std::remove_cvref_t<Value>;
        if constexpr (InlineValue<Failure>::value && !trivially_copied_and_destroyed<Failure>) {
            // Preserve the payload transfer for native ADL opt-ins with effects.
            state.template emplace<Payload<Failure>>(
                Payload<Failure>(std::in_place, std::forward<Value>(value))
            );
        } else {
            state.template emplace<Payload<Failure>>(std::in_place, std::forward<Value>(value));
        }
    }

    template<typename Failure>
        requires ContainsExact<Failure, Failures...> && (!InlineValue<Failure>::value)
    constexpr auto emplace(detail::Payload<Failure, false>&& box) & noexcept -> void {
        state.template emplace<Payload<Failure>>(std::move(box));
    }

    template<typename Failure>
        requires ContainsExact<Failure, Failures...> && (!InlineValue<Failure>::value)
    constexpr auto failure_box_if() & noexcept -> Payload<Failure>* {
        auto* box = std::get_if<Payload<Failure>>(std::addressof(state));
        return box != nullptr && box->get() != nullptr ? box : nullptr;
    }

    template<typename Failure>
        requires ContainsExact<Failure, Failures...>
    constexpr auto failure_if() & noexcept -> Failure* {
        auto* payload = std::get_if<Payload<Failure>>(std::addressof(state));
        return payload == nullptr ? nullptr : payload->get();
    }
};

// A protected scope with one possible failure only needs disengaged storage.
template<typename Failure>
class FailureReceiver<Outcome<void, Failure>> final {
    using Payload = detail::Payload<Failure, InlineValue<Failure>::value>;
    std::optional<Payload> state;

public:
    constexpr explicit operator bool() const noexcept { return state.has_value(); }

    template<typename Value>
        requires std::same_as<std::remove_cvref_t<Value>, Failure>
        && std::is_constructible_v<Failure, Value&&>
    constexpr auto emplace(Value&& value) & noexcept -> void {
        if constexpr (InlineValue<Failure>::value && !trivially_copied_and_destroyed<Failure>) {
            state.emplace(Payload(std::in_place, std::forward<Value>(value)));
        } else {
            state.emplace(std::in_place, std::forward<Value>(value));
        }
    }

    constexpr auto emplace(Payload&& box) & noexcept -> void
        requires (!InlineValue<Failure>::value)
    {
        state.emplace(std::move(box));
    }

    template<typename Value>
        requires std::same_as<Value, Failure> && (!InlineValue<Failure>::value)
    constexpr auto failure_box_if() & noexcept -> Payload* {
        return state && state->get() != nullptr ? std::addressof(*state) : nullptr;
    }

    template<typename Value>
        requires std::same_as<Value, Failure>
    constexpr auto failure_if() & noexcept -> Failure* {
        return state ? state->get() : nullptr;
    }
};

} // namespace detail

} // namespace carven::runtime
