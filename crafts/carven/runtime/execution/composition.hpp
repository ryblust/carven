#pragma once

#include <carven/runtime/execution/child.hpp>
#include <carven/runtime/text/utf8.hpp>

#include <optional>
#include <tuple>
#include <type_traits>
#include <utility>

namespace carven::runtime::execution {

enum class CompositionPolicy { WhenAll, WhenAny, FirstSuccessful, ForwardFirst };

namespace detail {

enum class CandidateState { Success, Failure, Cancelled };

struct UncheckedCompositionSite final {};

template<typename Input, bool Validate>
struct CompositionOperand final {
    Input operation;
    carven::runtime::SourceSite site;
};

template<typename Input>
struct BatchCompositionOperand final {
    Input operation;
};

template<typename Input>
struct CompositionInput;

template<typename Result, typename... Failures>
struct CompositionInput<AsyncOperation<Result, Failures...>> final {
    using Value = std::conditional_t<std::is_void_v<Result>, carven::runtime::Void, Result>;
    using ChildType = Child<Result, Failures...>;
    using CompletionType = Completion<Result, Failures...>;

    static constexpr bool validate = false;
    static constexpr bool batch_safe = false;
    static constexpr bool infallible = sizeof...(Failures) == 0;

    using ValidationSite = UncheckedCompositionSite;

    static auto operation(AsyncOperation<Result, Failures...>& input) noexcept
        -> AsyncOperation<Result, Failures...>& {
        return input;
    }

    static auto site(AsyncOperation<Result, Failures...>&) noexcept -> ValidationSite { return {}; }
};

template<typename Input, bool Validate>
struct CompositionInput<CompositionOperand<Input, Validate>> final {
    using Base = CompositionInput<Input>;
    using Value = typename Base::Value;
    using ChildType = typename Base::ChildType;
    using CompletionType = typename Base::CompletionType;
    static constexpr bool validate = Validate;
    static constexpr bool batch_safe = false;
    static constexpr bool infallible = Base::infallible;

    using ValidationSite =
        std::conditional_t<Validate, carven::runtime::SourceSite, UncheckedCompositionSite>;

    static auto operation(CompositionOperand<Input, Validate>& input) noexcept -> Input& {
        return input.operation;
    }

    static auto site(CompositionOperand<Input, Validate>& input) noexcept -> ValidationSite {
        if constexpr (Validate) {
            return input.site;
        } else {
            return {};
        }
    }
};

template<typename Input>
struct CompositionInput<BatchCompositionOperand<Input>> final {
    using Base = CompositionInput<Input>;
    using Value = typename Base::Value;
    using ChildType = typename Base::ChildType;
    using CompletionType = typename Base::CompletionType;
    using ValidationSite = UncheckedCompositionSite;

    static constexpr bool validate = false;
    static constexpr bool batch_safe = Base::infallible;
    static constexpr bool infallible = Base::infallible;

    static_assert(
        (std::is_arithmetic_v<Value> && !std::same_as<Value, char32_t>)
        || std::same_as<Value, carven::runtime::Void>
    );

    static auto operation(BatchCompositionOperand<Input>& input) noexcept -> Input& {
        return input.operation;
    }

    static auto site(BatchCompositionOperand<Input>&) noexcept -> ValidationSite { return {}; }
};

template<typename Output, typename Result, typename... Failures>
auto forward_nominal(Completion<Result, Failures...>& source) noexcept -> Output {
    auto output = std::optional<Output>();
    (
        [&]() noexcept {
            if (auto* failure = source.template failure_if<Failures>()) {
                output.emplace(Output::failure(carven::runtime::transfer(*failure)));
            }
        }(),
        ...);
    require_protocol(output.has_value());
    return std::move(*output);
}

template<bool Place, typename... Inputs>
struct CompositionSlots;

template<bool Place>
struct CompositionSlots<Place> final {
    explicit CompositionSlots(ChildScope&) noexcept {}

    template<std::size_t Count>
    auto fill(std::array<ChildSlot*, Count>&, std::size_t) noexcept -> void {}

    template<std::size_t Count>
    auto cancel_active(const std::array<bool, Count>&, std::size_t) noexcept -> void {}

    auto consume(std::size_t, std::size_t) noexcept -> CandidateState { std::terminate(); }

    auto validate(std::size_t, std::size_t) noexcept -> void { std::terminate(); }

    template<typename Output>
    auto failure(std::size_t, std::size_t) noexcept -> Output {
        std::terminate();
    }

    template<typename Product, typename Output>
    auto race_success(std::size_t, std::size_t) noexcept -> Output {
        std::terminate();
    }

    template<typename Output>
    auto forward_success(std::size_t, std::size_t) noexcept -> Output {
        std::terminate();
    }

    auto product() noexcept -> carven::runtime::Tuple<> { return {}; }
};

template<bool Place, typename Input, typename... Rest>
struct CompositionSlots<Place, Input, Rest...> final {
    using Traits = CompositionInput<Input>;
    using CompletionType = typename Traits::CompletionType;
    using Success = typename CompletionType::Success;
    using Ordinary = std::optional<CompletionType>;
    using Placed = typename ChildSuccessTarget<CompletionType>::Slot;
    // Reserve at most one frame allocation quantum above ordinary child storage.
    static constexpr bool offer = Place
        && !carven::runtime::detail::inline_success<typename Traits::Value>
        && !std::same_as<typename Traits::Value, carven::runtime::Void>
        && alignof(Placed) <= frame_alignment
        && sizeof(Placed) <= sizeof(Ordinary) + frame_alignment;
    typename Traits::ChildType child;
    std::conditional_t<offer, Placed, Ordinary> result;

    auto observed() noexcept -> CompletionType* {
        if constexpr (offer) {
            return std::get_if<CompletionType>(&result);
        } else {
            return result ? std::addressof(*result) : nullptr;
        }
    }

    [[no_unique_address]] typename Traits::ValidationSite validation_site;
    CompositionSlots<Place, Rest...> tail;

    // Member initialization starts each operation in input order. All members
    // are established before the driver dispatches any child startup.
    explicit CompositionSlots(ChildScope& scope, Input& input, Rest&... rest) noexcept
        : child(scope.start(std::move(Traits::operation(input)))),
          validation_site(Traits::site(input)),
          tail(scope, rest...) {
        if constexpr (offer) {
            child.frame_handle().promise().success_target.slot = &result;
        }
    }

    template<std::size_t Count>
    auto fill(std::array<ChildSlot*, Count>& children, std::size_t index) noexcept -> void {
        children[index] = &child.slot;
        tail.fill(children, index + 1);
    }

    template<std::size_t Count>
    auto cancel_active(const std::array<bool, Count>& active, std::size_t index) noexcept -> void {
        if (active[index]) {
            cancel(child);
        }
        tail.cancel_active(active, index + 1);
    }

    auto consume(std::size_t selected, std::size_t index) noexcept -> CandidateState {
        if (selected != index) {
            return tail.consume(selected, index + 1);
        }
        if constexpr (offer) {
            if (std::holds_alternative<Success>(result)) {
                require_protocol(child.slot.frame.done());
                child.frame_handle().promise().success_target.slot = nullptr;
                child.discard();
                return CandidateState::Success;
            }
        }
        require_protocol(observed() == nullptr);
        if constexpr (offer) {
            result.template emplace<CompletionType>(child.observe().await_resume());
        } else {
            result.emplace(child.observe().await_resume());
        }
        auto* completion = observed();
        if (completion->success_if() != nullptr) {
            return CandidateState::Success;
        }
        return completion->is_cancelled() ? CandidateState::Cancelled : CandidateState::Failure;
    }

    auto value() noexcept -> typename Traits::Value {
        if constexpr (offer) {
            if (auto* placed = std::get_if<Success>(&result)) {
                return typename Traits::Value(carven::runtime::transfer(placed->value));
            }
        }
        auto* completion = observed();
        require_protocol(completion && completion->success_if() != nullptr);
        if constexpr (std::is_void_v<typename Traits::Value>
                      || std::same_as<typename Traits::Value, carven::runtime::Void>) {
            return {};
        } else {
            return
                typename Traits::Value(carven::runtime::transfer(completion->success_if()->value));
        }
    }

    auto validate(std::size_t selected, std::size_t index) noexcept -> void {
        if (selected != index) {
            tail.validate(selected, index + 1);
            return;
        }
        if constexpr (Traits::validate) {
            carven::runtime::checked_unicode_scalar(
                observed()->success_if()->value,
                validation_site
            );
        }
    }

    template<typename Output>
    auto failure(std::size_t selected, std::size_t index) noexcept -> Output {
        if (selected != index) {
            return tail.template failure<Output>(selected, index + 1);
        }
        auto* completion = observed();
        require_protocol(completion != nullptr);
        return forward_nominal<Output>(*completion);
    }

    template<typename Product, typename Output>
    auto race_success(std::size_t selected, std::size_t index) noexcept -> Output {
        if (selected != index) {
            return tail.template race_success<Product, Output>(selected, index + 1);
        }
        return Output::success_from([&]() noexcept -> Product {
            return {.head = selected, .tail = {.head = value(), .tail = {}}};
        });
    }

    template<typename Output>
    auto forward_success(std::size_t selected, std::size_t index) noexcept -> Output {
        if (selected != index) {
            return tail.template forward_success<Output>(selected, index + 1);
        }
        return Output::adopt_success(std::move(*observed()));
    }

    auto product() noexcept -> carven::runtime::
        Tuple<typename Traits::Value, typename CompositionInput<Rest>::Value...> {
        return {.head = value(), .tail = tail.product()};
    }
};

// The barrier has established successful terminal frames. Scalar snapshots
// can be delivered directly, without an intermediate Completion per input.
template<typename... Inputs>
struct BatchCompositionSlots;

template<>
struct BatchCompositionSlots<> final {
    explicit BatchCompositionSlots(ChildScope&) noexcept {}

    template<std::size_t Count>
    auto fill(std::array<ChildSlot*, Count>&, std::size_t) noexcept -> void {}

    auto consume_product() noexcept -> carven::runtime::Tuple<> { return {}; }
};

template<typename Input, typename... Rest>
struct BatchCompositionSlots<Input, Rest...> final {
    using Traits = CompositionInput<Input>;
    using Value = typename Traits::Value;
    static_assert(
        Traits::infallible
        && ((std::is_arithmetic_v<Value> && !std::same_as<Value, char32_t>)
            || std::same_as<Value, carven::runtime::Void>)
    );
    typename Traits::ChildType child;
    BatchCompositionSlots<Rest...> tail;

    explicit BatchCompositionSlots(ChildScope& scope, Input& input, Rest&... rest) noexcept
        : child(scope.start(std::move(Traits::operation(input)))),
          tail(scope, rest...) {}

    template<std::size_t Count>
    auto fill(std::array<ChildSlot*, Count>& children, std::size_t index) noexcept -> void {
        children[index] = &child.slot;
        tail.fill(children, index + 1);
    }

    auto consume_product() noexcept
        -> carven::runtime::Tuple<Value, typename CompositionInput<Rest>::Value...> {
        const auto frame = child.frame_handle();
        require_protocol(frame.done());
        const auto* success = frame.promise().completion.success_if();
        require_protocol(success != nullptr);
        const auto value = [&]() noexcept -> Value {
            if constexpr (std::same_as<Value, carven::runtime::Void>) {
                return {};
            } else {
                return success->value;
            }
        }();
        child.discard();
        return {.head = value, .tail = tail.consume_product()};
    }
};

} // namespace detail

template<bool Validate, typename Input>
auto composition_operand(Input input, carven::runtime::SourceSite site) noexcept
    -> detail::CompositionOperand<Input, Validate> {
    return {.operation = std::move(input), .site = site};
}

// Private generated-code proof: frame cleanup and retained input loans are
// unobservable until every input completes. Merely having no nominal failures
// does not establish this property for a native or source operation.
template<typename Input>
auto batch_composition_operand(Input input) noexcept -> detail::BatchCompositionOperand<Input> {
    return {.operation = std::move(input)};
}

// One activation owns the barrier, result commitment, and lexical child drain.
// Generated direct awaits embed it in the caller; cold composition uses the same
// activation inside an ordinary operation. Admission proves that retaining each
// input frame until the barrier has no observable cleanup or borrowing effects.
template<typename Result, typename... Inputs>
class BatchedComposition final {
    using Output = Completion<Result>;
    static constexpr auto count = sizeof...(Inputs);
    static_assert(count != 0 && (detail::CompositionInput<Inputs>::infallible && ...));
    static_assert(std::same_as<
                  Result,
                  carven::runtime::Tuple<typename detail::CompositionInput<Inputs>::Value...>>);

    class Activation final {
    public:
        ChildScope scope;
        detail::BatchCompositionSlots<Inputs...> slots;
        WhenAllAwaiter<count> barrier;

        explicit Activation(OperationState& caller, Inputs&... values) noexcept
            : scope(caller),
              slots(scope, values...),
              barrier([&]() noexcept {
                  auto children = std::array<detail::ChildSlot*, count>();
                  slots.fill(children, 0);
                  return children;
              }()) {}
    };

    std::tuple<Inputs...> inputs;
    std::optional<Activation> activation;
    std::optional<Output> output;

    auto commit(bool successful) noexcept -> void {
        if (stop_requested()) {
            output.emplace(Output::stopped());
        } else if (!successful || cancel_requested()) {
            output.emplace(Output::cancelled());
        } else {
            // Admission excludes source cleanup, borrowed backing, and native
            // reentry. No new stop or cancellation can appear while copying
            // successful scalar values and releasing their terminal frames.
            output.emplace(Output::success_from([&]() noexcept -> Result {
                return activation->slots.consume_product();
            }));
        }
    }

public:
    explicit BatchedComposition(Inputs... values) noexcept
        : inputs(std::move(values)...) {}

    BatchedComposition(const BatchedComposition&) = delete;
    BatchedComposition(BatchedComposition&&) = delete;
    auto operator=(const BatchedComposition&) -> BatchedComposition& = delete;
    auto operator=(BatchedComposition&&) -> BatchedComposition& = delete;

    class WaitAwaiter final {
        BatchedComposition& owner;

    public:
        explicit WaitAwaiter(BatchedComposition& value) noexcept
            : owner(value) {}

        auto await_ready() const noexcept -> bool { return false; }

        template<typename Promise>
        auto await_suspend(std::coroutine_handle<Promise> handle) noexcept -> bool {
            detail::require_protocol(!owner.activation && !owner.output);
            if (stop_requested()) {
                owner.output.emplace(Output::stopped());
                return false;
            }
            if (cancel_requested()) {
                owner.output.emplace(Output::cancelled());
                return false;
            }
            std::apply(
                [&](auto&... values) noexcept {
                    owner.activation.emplace(handle.promise().state, values...);
                },
                owner.inputs
            );
            return owner.activation->barrier.await_suspend(handle);
        }

        auto await_resume() const noexcept -> void {
            if (owner.activation) {
                owner.commit(owner.activation->barrier.await_resume());
            }
        }
    };

    class CloseAwaiter final {
        std::optional<ChildScope::CloseAwaiter> closing;

    public:
        explicit CloseAwaiter(BatchedComposition& owner) noexcept {
            detail::require_protocol(owner.output.has_value());
            if (owner.activation) {
                closing.emplace(
                    owner.activation->scope,
                    owner.output->success_if() != nullptr ? ClosingPolicy::CloseOnly
                                                          : ClosingPolicy::RequestCancelAndClose
                );
            }
        }

        auto await_ready() const noexcept -> bool { return !closing || closing->await_ready(); }

        template<typename Promise>
        auto await_suspend(std::coroutine_handle<Promise> handle) noexcept -> bool {
            return closing->await_suspend(handle);
        }

        auto await_resume() const noexcept -> void {
            if (closing) {
                closing->await_resume();
            }
        }
    };

    auto wait() noexcept -> WaitAwaiter { return WaitAwaiter(*this); }

    auto close() noexcept -> CloseAwaiter { return CloseAwaiter(*this); }

    auto take() noexcept -> Output {
        detail::require_protocol(output.has_value());
        return stop_requested() ? Output::stopped() : std::move(*output);
    }

    // A direct scalar await copies the closed result while its activation still owns it.
    auto project_scalar(Result& destination) const noexcept -> Completion<void>
        requires (detail::CompositionInput<Inputs>::batch_safe && ...)
    {
        static_assert(std::is_trivially_copy_assignable_v<Result>);
        detail::require_protocol(output.has_value());
        if (stop_requested() || output->is_stopped()) {
            return Completion<void>::stopped();
        }
        if (const auto* success = output->success_if()) {
            destination = success->value;
            return Completion<void>::success();
        }
        detail::require_protocol(output->is_cancelled());
        return Completion<void>::cancelled();
    }
};

template<typename Result, typename... Inputs>
auto activate_batch(Inputs... inputs) noexcept -> BatchedComposition<Result, Inputs...> {
    static_assert((detail::CompositionInput<Inputs>::batch_safe && ...));
    return BatchedComposition<Result, Inputs...>(std::move(inputs)...);
}

template<typename Result, typename... Inputs>
auto compose_batched(Inputs... inputs) noexcept -> AsyncOperation<Result> {
    auto activation = activate_batch<Result>(std::move(inputs)...);
    co_await activation.wait();
    co_await activation.close();
    co_return activation.take();
}

// Private generated-code ABI. Input parameters own cold operations; constructing
// or discarding this coroutine does not start them. Product delivery follows
// the normal value transfer requirements of each completed slot.
template<
    CompositionPolicy Policy,
    typename Result,
    typename... Failures,
    typename Destination,
    typename... Inputs>
auto compose_to(Destination destination, Inputs... inputs) noexcept
    -> AsyncOperation<Result, Failures...> {
    using Output = Completion<Result, Failures...>;
    constexpr auto count = sizeof...(Inputs);
    if (stop_requested()) {
        co_return Output::stopped();
    }
    if (cancel_requested()) {
        co_return Output::cancelled();
    }
    if constexpr (count == 0) {
        static_assert(Policy == CompositionPolicy::WhenAll && std::is_void_v<Result>);
        co_return Output::success();
    } else {
        auto scope = ChildScope(co_await current_activation());
        auto slots = detail::CompositionSlots<!std::is_null_pointer_v<Destination>, Inputs...>(
            scope,
            inputs...
        );
        auto children = std::array<detail::ChildSlot*, count>();
        slots.fill(children, 0);
        auto active = std::array<bool, count>();
        active.fill(true);
        auto remaining = count;
        // Race records a failure here; other policy instantiations only read it.
        // NOLINTNEXTLINE(misc-const-correctness)
        auto fallback = std::optional<std::size_t>();
        auto output = std::optional<Output>();
        while (remaining != 0) {
            if (stop_requested()) {
                output.emplace(Output::stopped());
                break;
            }
            if (cancel_requested()) {
                output.emplace(Output::cancelled());
                break;
            }
            const auto selected = co_await WaitReadyAwaiter<count>(children, &active, true);
            if (stop_requested()) {
                output.emplace(Output::stopped());
                break;
            }
            if (selected.head == count || cancel_requested()) {
                output.emplace(Output::cancelled());
                break;
            }
            const auto state = slots.consume(selected.head, 0);
            active[selected.head] = false;
            --remaining;
            if (cancel_requested()) {
                output.emplace(Output::cancelled());
                break;
            }
            if (state == detail::CandidateState::Success) {
                slots.validate(selected.head, 0);
            }
            if constexpr (Policy == CompositionPolicy::WhenAll) {
                if (state == detail::CandidateState::Failure) {
                    output.emplace(slots.template failure<Output>(selected.head, 0));
                    break;
                }
                if (state == detail::CandidateState::Cancelled && !output) {
                    // Cancellation owns no source payload; a later failure can replace it.
                    output.emplace(Output::cancelled());
                    slots.cancel_active(active, 0);
                }
            } else {
                if (state == detail::CandidateState::Success) {
                    if constexpr (Policy == CompositionPolicy::ForwardFirst) {
                        output.emplace(slots.template forward_success<Output>(selected.head, 0));
                    } else {
                        output.emplace(
                            slots.template race_success<Result, Output>(selected.head, 0)
                        );
                    }
                    break;
                }
                if constexpr (Policy == CompositionPolicy::WhenAny
                              || Policy == CompositionPolicy::ForwardFirst) {
                    output.emplace(
                        state == detail::CandidateState::Cancelled
                            ? Output::cancelled()
                            : slots.template failure<Output>(selected.head, 0)
                    );
                    break;
                } else if (state == detail::CandidateState::Failure && !fallback) {
                    fallback = selected.head;
                }
            }
        }
        if (!output) {
            if (cancel_requested()) {
                output.emplace(Output::cancelled());
            } else if constexpr (Policy == CompositionPolicy::WhenAll) {
                if constexpr (std::is_null_pointer_v<Destination>) {
                    output.emplace(Output::success_from([&]() noexcept -> Result {
                        return slots.product();
                    }));
                } else {
                    output.emplace(Output::success());
                }
            } else {
                output.emplace(
                    fallback ? slots.template failure<Output>(*fallback, 0) : Output::cancelled()
                );
            }
        }
        co_await scope.close(
            remaining != 0 ? ClosingPolicy::RequestCancelAndClose : ClosingPolicy::CloseOnly
        );
        // A successful WhenAll has observed every child. Closing that scope
        // cannot suspend. Publish only after the terminal checks, while the
        // child completions still own the values in input order.
        if constexpr (!std::is_null_pointer_v<Destination>) {
            if (stop_requested()) {
                co_return Output::stopped();
            }
            if (output->success_if() != nullptr) {
                destination->initialize(
                    [&]() noexcept -> typename std::remove_pointer_t<Destination>::FactoryResult {
                        return slots.product();
                    }
                );
            }
            co_return std::move(*output);
        } else {
            co_return stop_requested() ? Output::stopped() : std::move(*output);
        }
    }
}

template<CompositionPolicy Policy, typename Result, typename... Failures, typename... Inputs>
auto compose(Inputs&&... inputs) noexcept -> AsyncOperation<Result, Failures...> {
    return compose_to<Policy, Result, Failures...>(nullptr, std::forward<Inputs>(inputs)...);
}

template<typename Result, typename... Failures, typename Destination, typename... Inputs>
auto when_all_into(Destination& destination, Inputs&&... inputs) noexcept
    -> AsyncOperation<void, Failures...> {
    static_assert(std::same_as<std::remove_cv_t<typename Destination::FactoryResult>, Result>);
    return compose_to<CompositionPolicy::WhenAll, void, Failures...>(
        &destination,
        std::forward<Inputs>(inputs)...
    );
}

template<typename Result, typename... Failures, typename... Inputs>
auto when_all(Inputs... inputs) noexcept -> AsyncOperation<Result, Failures...> {
    if constexpr (sizeof...(Inputs) != 0
                  && sizeof...(Failures) == 0
                  && (detail::CompositionInput<Inputs>::batch_safe && ...)) {
        return compose_batched<Result>(std::move(inputs)...);
    } else {
        return compose<CompositionPolicy::WhenAll, Result, Failures...>(std::move(inputs)...);
    }
}

template<typename Result, typename... Failures, typename... Inputs>
auto when_any(Inputs... inputs) noexcept -> AsyncOperation<Result, Failures...> {
    return compose<CompositionPolicy::WhenAny, Result, Failures...>(std::move(inputs)...);
}

template<typename Result, typename... Failures, typename... Inputs>
auto first_successful(Inputs... inputs) noexcept -> AsyncOperation<Result, Failures...> {
    return compose<CompositionPolicy::FirstSuccessful, Result, Failures...>(std::move(inputs)...);
}

} // namespace carven::runtime::execution
