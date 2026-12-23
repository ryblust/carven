#pragma once

#include "execution.hpp"

namespace carven::evaluation::native {

class Completion final {
    struct OutputChunk final {
        bool error;
        carven::runtime::String text;
    };

    Object result; // Success, typed failure, or an owned stop message.
    std::vector<Object> elements;
    std::vector<OutputChunk> output;
    std::size_t printed = 0;
    std::size_t construction = 0;
    std::size_t disposition = 0;
    bool output_exhausted = false;
    bool construction_exhausted = false;

    friend class Selected;

public:
    Completion() noexcept = default;
    Completion(Object result, std::size_t construction) noexcept;
    Completion(std::vector<Object> elements, std::size_t construction) noexcept;
    static auto failure(Object value, std::size_t work, std::size_t index) noexcept -> Completion;
    static auto stopped() noexcept -> Completion;
    static auto stopped(std::string_view message) noexcept -> Completion;
    auto take_stop_message(std::string_view fallback) noexcept -> carven::runtime::String;

    auto is_stopped() const noexcept -> bool { return disposition == 1; }

    auto failed() const noexcept -> bool { return disposition >= 2; }

    auto failure_index() const noexcept -> std::size_t { return disposition - 2; }

    auto take_value() noexcept -> Object;

    template<class Value>
    auto take_into(Value& output) noexcept -> bool {
        auto* owned = result.get<Value>();
        if (owned == nullptr) {
            return false;
        }
        output = std::move(*owned);
        result = Object();
        return true;
    }

    auto take_element(std::size_t index) noexcept -> Object;
    auto take_output(std::size_t index) noexcept -> carven::runtime::String;
    auto output_error(std::size_t index) const noexcept -> bool;

    auto output_count() const noexcept -> std::size_t { return output.size(); }

    auto output_bytes() const noexcept -> std::size_t { return printed; }

    auto output_limited() const noexcept -> bool { return output_exhausted; }

    static auto exhausted() noexcept -> Completion {
        auto result = Completion();
        result.construction_exhausted = true;
        return result;
    }

    auto construction_limited() const noexcept -> bool { return construction_exhausted; }

    auto work() const noexcept -> std::size_t { return construction; }

    auto element_payload_work() const noexcept -> std::size_t;

    auto element_count() const noexcept -> std::size_t { return elements.size(); }
};

} // namespace carven::evaluation::native
