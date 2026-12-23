#include <carven/runtime/execution/completion.hpp>
#include <carven/runtime/simd/simd.hpp>
#include <carven/runtime/text/view.hpp>
#include <carven/runtime/value/outcome.hpp>

#include <algorithm>
#include <array>
#include <cstdio>
#include <string_view>
#include <type_traits>
#include <utility>

namespace failure_receiver_test {

struct Incomplete;

struct InlineFailure final {
    static inline int live = 0;

    int value;

    explicit InlineFailure(int value) noexcept
        : value(value) {
        ++live;
    }

    InlineFailure(const InlineFailure& source) noexcept
        : value(source.value) {
        ++live;
    }

    InlineFailure(InlineFailure&& source) noexcept
        : value(std::exchange(source.value, -1)) {
        ++live;
    }

    auto operator=(const InlineFailure&) -> InlineFailure& = delete;
    auto operator=(InlineFailure&&) -> InlineFailure& = delete;

    ~InlineFailure() { --live; }

    friend auto carven_inline_value(InlineFailure*) noexcept -> std::true_type;
};

struct OtherFailure final {};

auto deliver_text(carven::runtime::String value, std::string_view expected) -> bool {
    using namespace carven::runtime;
    using Result = Outcome<String, OtherFailure>;
    using Pending = execution::Completion<String, OtherFailure>;
    auto resumed = Result::adopt_success(Pending::adopt_success(Result::success_from([&] {
        return std::move(value);
    })));
    SuccessBinding<String> bound(resumed);
    if (resumed.success_if() || bound.get().as_str() != expected) {
        return false;
    }
    bound.get().append("!");
    const auto changed = bound.get().as_str();
    return changed.size() == expected.size() + 1
        && changed.starts_with(expected)
        && changed.back() == '!';
}

auto read_owned_results() -> bool {
    using carven::runtime::String;
    constexpr auto long_text = "a string too long for the inline character buffer";
    const auto frozen = String::from_static("frozen");
    return deliver_text(String {}, "")
        && deliver_text(String::from_str("short"), "short")
        && deliver_text(String::from_str(long_text), long_text)
        && deliver_text(frozen, "frozen");
}

auto read_borrowed_results() -> bool {
    using namespace carven::runtime;
    const char text[] = "view";
    using Text = Outcome<std::string_view, OtherFailure>;
    auto first = Text::success(text);
    auto suspended =
        execution::Completion<std::string_view, OtherFailure>::adopt_success(std::move(first));
    auto resumed = Text::adopt_success(std::move(suspended));
    const SuccessBinding<std::string_view> bound(resumed);
    const auto bytes = text_bytes(bound.get());
    const auto slice = Outcome<Slice<std::uint8_t>, OtherFailure>::success(bytes);
    const auto tail = slice.success_if()->value.slice(1, bytes.size(), SourceSite::native());
    const auto end = tail.slice(tail.size(), tail.size(), SourceSite::native());
    const auto chars = Outcome<StrCharsView, OtherFailure>::success(text_chars(bound.get()));
    return bound.get().data() == text
        && slice.success_if()->value.data() == bytes.data()
        && tail.data() == bytes.data() + 1
        && tail[2] == 'w'
        && end.empty()
        && end.data() == bytes.data() + bytes.size()
        && *chars.success_if()->value.begin() == U'v';
}

// A caught payload is const even when the original failure was moved in.
auto rethrow_failure() noexcept -> bool {
    using carven::runtime::Outcome;
    using carven::runtime::detail::FailureReceiver;
    FailureReceiver<Outcome<void, InlineFailure, OtherFailure>> inner;
    FailureReceiver<Outcome<void, InlineFailure>> outer;
    if (inner || outer) {
        return false;
    }

    inner.emplace(InlineFailure(42));
    const auto* caught = inner.failure_if<InlineFailure>();
    if (!inner
        || caught == nullptr
        || caught->value != 42
        || inner.failure_if<OtherFailure>() != nullptr) {
        return false;
    }

    outer.emplace(*caught);
    const auto* rethrown = outer.failure_if<InlineFailure>();
    return outer && rethrown != nullptr && rethrown->value == 42 && caught->value == 42;
}

auto forward_box() -> bool {
    using namespace carven::runtime;

    struct Failure {
        int value;
    };

    detail::FailureReceiver<Outcome<void, Failure>> first;
    detail::FailureReceiver<Outcome<void, OtherFailure, Failure>> second;
    first.emplace(Failure {42});
    const auto* original = first.failure_if<Failure>();
    auto* box = first.failure_box_if<Failure>();
    if (!box || !original) {
        return false;
    }
    second.emplace(std::move(*box));
    auto* pending = second.failure_box_if<Failure>();
    if (!pending || first.failure_box_if<Failure>() || second.failure_if<Failure>() != original) {
        return false;
    }
    auto result = Outcome<int, Failure>::failure(std::move(*pending));
    return !second.failure_box_if<Failure>()
        && result.failure_if<Failure>() == original
        && original->value == 42;
}

// Both producers must leave empty carriers, even when the payload itself is null.
template<typename Pointer>
auto transfer_pointers(Pointer expected) -> bool {
    using Result = carven::runtime::Outcome<Pointer, OtherFailure>;
    std::array sources {Result::success(expected), Result::success_from([=] { return expected; })};
    for (auto& source : sources) {
        const auto* value = std::as_const(source).success_if();
        if (!value || value->value != expected) {
            return false;
        }
        auto adopted = Result::adopt_success(std::move(source));
        carven::runtime::SuccessBinding<Pointer> bound(adopted);
        if (adopted.success_if() || bound.get() != expected) {
            return false;
        }
    }
    return std::ranges::all_of(sources, [](const auto& source) {
        return source.success_if() == nullptr;
    });
}

auto verify() -> int {
    using carven::runtime::Outcome;
    using carven::runtime::simd::U8x16;
    // Copying an empty view never needs the layout of its elements.
    constexpr carven::runtime::Slice<Incomplete> empty;
    constexpr auto copy = empty;
    static_assert(copy.empty() && copy.data() == nullptr);
    const auto lanes = Outcome<U8x16, OtherFailure>::success_from([] { return U8x16::splat(42); });
    int target = 42;
    if (!transfer_pointers<std::array<Incomplete, 1>*>(nullptr)
        || !transfer_pointers(&target)
        || !lanes.success_if()
        || lanes.success_if()->value.lane<0>() != 42
        || !read_borrowed_results()
        || !read_owned_results()
        || !rethrow_failure()
        || !forward_box()
        || InlineFailure::live != 0) {
        std::fputs("native outcome lost its value, rethrown failure, or cleanup\n", stderr);
        return 1;
    }
    return 0;
}

} // namespace failure_receiver_test

auto main() -> int {
    return failure_receiver_test::verify();
}
