#include "arguments.hpp"

#include <exception>
#include <utility>

#if defined(PRODUCTS_ASYNC_SIMPLE)
#include "async_executor.hpp"
#include <async_simple/coro/Lazy.h>
#else
#include <carven/runtime/execution/composition.hpp>
#include <carven/runtime/execution/execution.hpp>
#endif

namespace {

enum class Case { Sync, Ready, Yield, Stored, StoredYield, JoinReady, JoinYield };
using carven_result = std::uint64_t;

#if defined(PRODUCTS_ASYNC_SIMPLE)
template<bool deferred>
auto leaf(std::uint64_t value) -> async_simple::coro::Lazy<carven_result> {
    if constexpr (deferred) {
        co_await async_simple::coro::Yield{};
    }
    co_return value + 1;
}
#else
namespace execution = carven::runtime::execution;
using Operation = execution::AsyncOperation<carven_result>;
using Completion = execution::Completion<carven_result>;

template<bool deferred>
auto leaf(std::uint64_t value) noexcept -> Operation {
    if constexpr (deferred) {
        co_await execution::await_yield_once();
    }
    co_return Completion::success(value + 1);
}
#endif

template<Case mode>
auto run(std::uint64_t count)
#if defined(PRODUCTS_ASYNC_SIMPLE)
    -> async_simple::coro::Lazy<carven_result> {
#else
    noexcept -> execution::AsyncOperation<void> {
#endif
    constexpr auto deferred =
        mode == Case::Yield || mode == Case::StoredYield || mode == Case::JoinYield;
    std::uint64_t checksum = 0;
    const auto start = products::Clock::now();
    for (std::uint64_t index = 0; index < count; ++index) {
        const auto value = (42 + index) % 1048576;
        if constexpr (mode == Case::Sync) {
            checksum += value + 1;
        } else if constexpr (mode == Case::Stored || mode == Case::StoredYield) {
            auto pending = leaf<deferred>(value);
            const auto following = value + 1;
#if defined(PRODUCTS_ASYNC_SIMPLE)
            checksum += co_await std::move(pending) + following;
#else
            const auto result = co_await std::move(pending);
            checksum += result.success_if()->value + following;
#endif
        } else {
#if defined(PRODUCTS_ASYNC_SIMPLE)
            checksum += co_await leaf<deferred>(value);
#else
            if constexpr (mode == Case::JoinReady || mode == Case::JoinYield) {
                using Product = carven::runtime::Tuple<carven_result, carven_result>;
                auto left = leaf<deferred>(value);
                auto right = leaf<deferred>(value + 1);
                auto children = execution::BatchedComposition<Product, Operation, Operation>(
                    std::move(left), std::move(right));
                co_await children.wait();
                co_await children.close();
                const auto result = children.take();
                const auto& values = result.success_if()->value;
                checksum += values.head + values.tail.head;
            } else {
                // Match the generated immediately awaited scalar leaf's fused path.
                if constexpr (deferred) {
                    co_await execution::await_yield_once();
                }
                checksum += value + 1;
            }
#endif
        }
    }
    products::report(start, count, checksum);
#if defined(PRODUCTS_ASYNC_SIMPLE)
    co_return checksum;
#else
    co_return execution::Completion<void>::success();
#endif
}

template<Case mode>
auto drive(std::uint64_t count) -> void {
#if defined(PRODUCTS_ASYNC_SIMPLE)
    auto executor = async_benchmark::async_simple_baseline::FifoExecutor{};
    bool done = false;
    executor.dispatch([&] {
        run<mode>(count).directlyStart([&](async_simple::Try<carven_result> result) {
            if (result.hasError()) {
                std::abort();
            }
            done = true;
        }, &executor);
    });
    while (!executor.empty()) {
        if (done) {
            std::abort();
        }
        executor.resume_one();
    }
    if (!done) {
        std::terminate();
    }
#else
    execution::drive_root(run<mode>(count));
#endif
}

} // namespace

auto main(int argc, char** argv) -> int {
    if (argc != 3) {
        return 2;
    }
    const auto name = std::string_view(argv[1]);
    const auto count = products::count(argv[2]);
    if (name == "sync") {
        drive<Case::Sync>(count);
    } else if (name == "ready") {
        drive<Case::Ready>(count);
    } else if (name == "yield") {
        drive<Case::Yield>(count);
    } else if (name == "stored") {
        drive<Case::Stored>(count);
    } else if (name == "stored_yield") {
        drive<Case::StoredYield>(count);
#if !defined(PRODUCTS_ASYNC_SIMPLE)
    } else if (name == "join2_ready") {
        drive<Case::JoinReady>(count);
    } else if (name == "join2_yield") {
        drive<Case::JoinYield>(count);
#endif
    } else {
        return 2;
    }
    return 0;
}
