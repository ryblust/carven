#pragma once
#include <carven/runtime/call/callable.hpp>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <optional>
#if defined(_WIN32)
#include <windows.h>
#else
#include <pthread.h>
#endif
#include <type_traits>
#include <utility>
#include <vector>

#include <carven/runtime/collection/vector.hpp>
#include <carven/runtime/collection/slice.hpp>
#include <carven/runtime/value/tuple.hpp>

namespace carven::runtime::parallel {

template<class T, class Work, bool Measured>
class Queue {
    using One = decltype(std::declval<Work>()(std::declval<T>()));

    struct Row {
        std::optional<T> input;
        std::optional<One> result;
        std::size_t bytes = 0;
    };

    // The caller's test scope encloses every worker join. Each worker owns its
    // copy of the report descriptor, with the same immutable module/case names.
    std::optional<carven::runtime::TestReportContext> report;
    Work work;
    std::vector<Row> ring;
#if defined(_WIN32)
    using Thread = HANDLE;
#else
    using Thread = pthread_t;
#endif
    std::vector<Thread> threads;
    std::mutex mutex;
    std::condition_variable ready, completed;
    std::size_t submitted = 0, claimed = 0, retired = 0;
    // The caller owns these counters. Keep the overflow count so a large
    // charge can be retired without losing the outstanding sum.
    std::size_t pending_bytes = 0, pending_bytes_overflows = 0;
    bool closing = false;
    std::atomic<bool> stopped {false};

    bool has_work() const {
        return claimed < submitted && !stopped.load(std::memory_order_relaxed);
    }

    void compute(std::unique_lock<std::mutex>& lock) {
        auto& row = ring[claimed++ % ring.size()];
        lock.unlock();
        auto result = work(std::move(*row.input));
        row.input.reset();
        lock.lock();
        if (!result.success_if()) {
            stopped.store(true, std::memory_order_relaxed);
        }
        row.result.emplace(std::move(result));
        completed.notify_one();
    }

    void run() {
        std::unique_lock lock(mutex);
        for (;;) {
            ready.wait(lock, [&] { return closing || has_work(); });
            if (closing) {
                return;
            }
            compute(lock);
        }
    }

    void run_worker() {
        auto context = report;
        carven::runtime::active_test_report = context ? &*context : nullptr;
        run();
        carven::runtime::active_test_report = nullptr;
    }

#if defined(_WIN32)
    static DWORD WINAPI entry(void* pointer) {
        static_cast<Queue*>(pointer)->run_worker();
        return 0;
    }

    bool start(Thread& thread) {
        thread = CreateThread(nullptr, 0, entry, this, 0, nullptr);
        return thread != nullptr;
    }

    static void join(Thread thread) {
        if (WaitForSingleObject(thread, INFINITE) != WAIT_OBJECT_0 || !CloseHandle(thread)) {
            std::terminate();
        }
    }
#else
    bool start(Thread& thread) {
        return pthread_create(
                   &thread,
                   nullptr,
                   [](void* pointer) -> void* {
                       static_cast<Queue*>(pointer)->run_worker();
                       return nullptr;
                   },
                   this
               )
            == 0;
    }

    static void join(Thread thread) {
        if (pthread_join(thread, nullptr) != 0) {
            std::terminate();
        }
    }
#endif
public:
    Queue(Work w, std::size_t slots, std::size_t width)
        : work(w),
          ring(width) {
        if (auto* current = carven::runtime::active_test_report) {
            report.emplace(*current);
        }
        threads.reserve(slots - 1);
        while (threads.size() + 1 < slots) {
            Thread thread {};
            if (!start(thread)) {
                break;
            }
            threads.push_back(thread);
        }
    }

    ~Queue() {
        {
            std::lock_guard lock(mutex);
            closing = true;
        }
        ready.notify_all();
        for (auto thread : threads) {
            join(thread);
        }
    }

    bool failed() const { return stopped.load(std::memory_order_relaxed); }

    bool reached(std::size_t ahead_bytes) const noexcept {
        return pending_bytes_overflows != 0 || pending_bytes >= ahead_bytes;
    }

    void send(T&& input, std::size_t bytes) {
        std::lock_guard lock(mutex);
        if (submitted - retired >= ring.size()) {
            std::terminate();
        }
        auto& row = ring[submitted++ % ring.size()];
        if constexpr (Measured) {
            row.bytes = bytes;
            const auto total = pending_bytes + bytes;
            pending_bytes_overflows += total < pending_bytes;
            pending_bytes = total;
        }
        row.input.emplace(std::move(input));
        ready.notify_one();
    }

    One receive() {
        std::unique_lock lock(mutex);
        auto& row = ring[retired % ring.size()];
        while (!row.result) {
            if (has_work()) {
                compute(lock);
            } else {
                completed.wait(lock);
            }
        }
        One result = std::move(*row.result);
        row.result.reset();
        if constexpr (Measured) {
            pending_bytes_overflows -= pending_bytes < row.bytes;
            pending_bytes -= row.bytes;
        }
        ++retired;
        return result;
    }
};

template<class Output, class Value, class... Errors>
Output forward_failure(Outcome<Value, Errors...>& from) noexcept {
    if (from.is_stopped()) {
        return Output::stopped();
    }
    std::optional<Output> result;
    auto take = [&]<class Error>() {
        if (auto* error = from.template failure_if<Error>()) {
            result.emplace(Output::failure(std::move(*error)));
        }
    };
    (take.template operator()<Errors>(), ...);
    if (!result) {
        std::terminate();
    }
    return std::move(*result);
}

template<bool Measured, class Prepared>
decltype(auto) prepared_input(Prepared& value) noexcept {
    if constexpr (Measured) {
        return tuple_get<0>(std::move(value));
    } else {
        return std::move(value);
    }
}

template<class Output, bool Measured, class Keys, class Prepare, class Work>
Output dispatch(
    Keys keys, Prepare prepare, Work work, std::size_t slots, std::size_t ahead_bytes = 0
) noexcept {
    using List = typename OutcomeTraits<Output>::Result;
    using InputResult = decltype(prepare(keys[0]));
    using Prepared = typename OutcomeTraits<InputResult>::Result;
    using Input = std::remove_cvref_t<decltype(prepared_input<Measured>(std::declval<Prepared&>()))>;
    if (!slots) {
        trap("parallel map requires a positive slot budget", SourceSite::native());
    }
    auto result = List::with_capacity(keys.size());
    const auto width = (std::min)(slots, keys.size());
    if (width < 2) {
        for (const auto& key : keys) {
            auto loaded = prepare(key);
            if (!loaded.success_if()) {
                return forward_failure<Output>(loaded);
            }
            auto computed = work(prepared_input<Measured>(loaded.success_if()->value));
            if (!computed.success_if()) {
                return forward_failure<Output>(computed);
            }
            result.push(std::move(computed.success_if()->value));
        }
    } else {
        auto window = width;
        if constexpr (Measured) {
            if (ahead_bytes != 0) {
                window += (std::min)(width, keys.size() - width);
            }
        }
        Queue<Input, Work, Measured> queue(work, width, window);
        std::size_t pending = 0;
        auto consume = [&]() -> std::optional<Output> {
            auto computed = queue.receive();
            --pending;
            if (!computed.success_if()) {
                return forward_failure<Output>(computed);
            }
            result.push(std::move(computed.success_if()->value));
            return std::nullopt;
        };
        for (const auto& key : keys) {
            while (pending && (pending == window || queue.failed()
                               || (Measured && pending >= width && queue.reached(ahead_bytes)))) {
                if (auto failure = consume()) {
                    return std::move(*failure);
                }
            }
            auto loaded = prepare(key);
            if (!loaded.success_if()) {
                while (pending) {
                    if (auto failure = consume()) {
                        return std::move(*failure);
                    }
                }
                return forward_failure<Output>(loaded);
            }
            auto& prepared = loaded.success_if()->value;
            auto bytes = std::size_t{0};
            if constexpr (Measured) {
                bytes = tuple_get<1>(prepared);
            }
            queue.send(prepared_input<Measured>(prepared), bytes);
            ++pending;
        }
        while (pending) {
            if (auto failure = consume()) {
                return std::move(*failure);
            }
        }
    }
    return Output::success_from([&]() noexcept { return std::move(result); });
}

// Queue destruction joins all workers on every exit. Only positions into the
// caller's stable slice enter the queue. No pointer escapes in an outcome.
template<class Output, class T, class Work>
Output ordered_map(Work work, Slice<T> items, std::size_t slots) noexcept {
    auto borrow = [](const T& value) noexcept {
        return Outcome<const T*>::success_from([&]() noexcept { return std::addressof(value); });
    };
    auto apply = [work](const T* value) noexcept { return work(*value); };
    return dispatch<Output, false>(items, borrow, apply, slots);
}

template<class Output, bool Measured, class K, class Prepare, class Result, class T>
Output ordered_map(
    FunctionRef<Result(T) noexcept> work, Slice<K> keys, Prepare prepare, std::size_t slots, std::size_t bytes
) noexcept {
    return dispatch<Output, Measured>(keys, prepare, work, slots, bytes);
}

}
