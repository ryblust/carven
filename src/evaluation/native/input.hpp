#pragma once

#include "completion.hpp"

#include <carven/runtime/execution/execution.hpp>
#include <carven/runtime/io/stream.hpp>

#include <algorithm>
#include <list>

namespace carven::evaluation::native {

namespace detail {

class InputRead;

}

struct InputWaiters {
    std::list<detail::InputRead*> queue;
};

namespace detail {

// A VM request joins at its await, and the first waiter owns the cursor until
// delivery or cancellation. An unstarted operation has no queue entry.
class InputRead final : public Pending::Action {
    using Cursor = runtime::io::detail::InputCursor;
    using Packet = runtime::io::detail::ByteView;
    using Error = runtime::io::detail::ReadError;
    std::shared_ptr<InputWaiters> waiting;
    std::size_t user_limit;
    runtime::io::detail::Request request;
    std::list<InputRead*>::iterator place;

    // A delivered result owns four tuple fields and two independent byte
    // vectors, in the native completion and in the semantic store respectively.
    static auto byte_budget(std::size_t allowance) noexcept -> std::size_t {
        return allowance < 4 ? 0 : (allowance - 4) / 2;
    }

public:
    InputRead(
        std::shared_ptr<InputWaiters> owner,
        std::uint8_t mode,
        std::size_t limit,
        std::size_t allowance
    ) noexcept
        : waiting(std::move(owner)),
          user_limit(limit),
          request {
              static_cast<runtime::io::detail::ReadMode>(mode),
              std::min(
                  limit,
                  mode == static_cast<std::uint8_t>(runtime::io::detail::ReadMode::Chunk)
                      ? std::max<std::size_t>(1, byte_budget(allowance))
                      : byte_budget(allowance)
              ),
              0
          },
          place(waiting->queue.insert(waiting->queue.end(), this)) {}

    ~InputRead() noexcept override { cancel(); }

    auto cancel() noexcept -> void override {
        if (place != waiting->queue.end()) {
            waiting->queue.erase(place);
            place = waiting->queue.end();
        }
    }

    auto advance() noexcept -> Pending::Progress override {
        if (place == waiting->queue.end()) {
            return Pending::Progress::Complete;
        }
        if (place != waiting->queue.begin()) {
            return Pending::Progress::Waiting;
        }
        auto& cursor = Cursor::process();
        if (cursor.ready(request)) {
            return Pending::Progress::Complete;
        }
        cursor.fill();
        return cursor.ready(request) ? Pending::Progress::Complete : Pending::Progress::Waiting;
    }

    // The cursor is process-wide. A different evaluation can consume input
    // between a host poll and the next dispatch. Recheck at active delivery.
    auto poll() noexcept -> Pending::Progress override {
        const auto progress = advance();
        return progress == Pending::Progress::Complete ? Pending::Progress::Runnable : progress;
    }

    auto wait(std::optional<std::int64_t> deadline) noexcept -> bool override {
        if (place == waiting->queue.end() || place != waiting->queue.begin()) {
            return false;
        }
        Cursor::process().wait(deadline);
        return true;
    }

    auto take_completion(std::size_t allowance) noexcept -> Completion override {
        if (place == waiting->queue.end()) {
            return Completion::stopped();
        }
        auto& cursor = Cursor::process();
        const auto ready = cursor.ready(request);
        runtime::execution::detail::require_protocol(
            place == waiting->queue.begin() && ready.has_value()
        );
        cancel();
        if (allowance < 4) {
            return Completion::exhausted();
        }
        const auto* packet = std::get_if<Packet>(&*ready);
        const auto* error = std::get_if<Error>(&*ready);
        if ((error && error->limited && request.limit < user_limit)
            || (packet && packet->bytes.size() > byte_budget(allowance))) {
            return Completion::exhausted();
        }
        const auto view = packet ? packet->bytes : std::span<const std::uint8_t>();
        auto values = std::vector<Object>();
        values.reserve(4);
        auto owned = runtime::Vector<std::uint8_t>::with_capacity(view.size());
        owned.append(runtime::Slice<std::uint8_t>(view));
        values.push_back(bytes(std::move(owned)));
        values.push_back(boolean(packet && packet->end));
        values.push_back(integer(error ? static_cast<std::uint32_t>(error->code) : 0, 32, true));
        values.push_back(boolean(error && error->limited));
        if (packet) {
            cursor.consume(view.size());
        }
        return Completion(std::move(values), view.size());
    }
};

} // namespace detail
} // namespace carven::evaluation::native
