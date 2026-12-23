#pragma once

#include <async_simple/Executor.h>

#include <cstdint>
#include <deque>
#include <exception>
#include <utility>

namespace async_benchmark::async_simple_baseline {

// async_simple intentionally leaves scheduling policy to Executor consumers.
// This benchmark supplies one host-thread FIFO: all priorities enqueue, and
// a popped callback no longer belongs to the queue when it resumes user code.
class FifoExecutor final : public async_simple::Executor {
    std::deque<Func> pending;
    bool executing = false;

public:
    FifoExecutor()
        : Executor("async benchmark single-thread FIFO") {}

    auto schedule(Func function) -> bool override {
        pending.push_back(std::move(function));
        return true;
    }

    auto schedule(Func function, std::uint64_t) -> bool override {
        return schedule(std::move(function));
    }

    auto currentThreadInExecutor() const -> bool override { return executing; }

    auto stat() const -> async_simple::ExecutorStat override {
        auto result = async_simple::ExecutorStat();
        result.pendingTaskCount = pending.size();
        return result;
    }

    auto getIOExecutor() -> async_simple::IOExecutor* override { return nullptr; }

    auto empty() const noexcept -> bool { return pending.empty(); }

    template<typename Function>
    auto dispatch(Function&& function) noexcept -> void {
        if (executing) {
            std::terminate();
        }
        executing = true;
        std::forward<Function>(function)();
        executing = false;
    }

    auto resume_one() noexcept -> void {
        if (pending.empty()) {
            std::terminate();
        }
        const auto function = std::move(pending.front());
        pending.pop_front();
        dispatch(function);
    }

protected:
    // Timer/IO workloads need a different executor and are not part of this
    // provider. In particular, do not use Executor's background timer thread.
    auto schedule(Func, Duration, std::uint64_t, async_simple::Slot*) -> void override {
        std::terminate();
    }
};

} // namespace async_benchmark::async_simple_baseline
