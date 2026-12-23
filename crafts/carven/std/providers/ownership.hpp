#pragma once

#include <carven/runtime/collection/vector.hpp>
#include <carven/runtime/hosting/enumeration.hpp>
#include <carven/runtime/text/string.hpp>
#include <carven/std/channel/native.hpp>
#include <carven/std/fs/native.hpp>
#include <carven/std/process/native.hpp>

#include <cstddef>
#include <limits>
#include <tuple>
#include <type_traits>
#include <utility>

namespace carven::standard::native {

// Counts source-visible owned capacity and text bytes. OS state and arbitrary
// allocations inside an external operation are outside this construction metric.
inline auto sum_work(std::size_t first, std::size_t second) noexcept -> std::size_t {
    return second > std::numeric_limits<std::size_t>::max() - first
        ? std::numeric_limits<std::size_t>::max()
        : first + second;
}

template<typename T>
struct Payload;

template<typename... Fields>
consteval auto supported_fields(std::type_identity<std::tuple<Fields...>>) noexcept -> bool {
    return (Payload<Fields>::supported && ...);
}

template<typename... Fields>
consteval auto variable_fields(std::type_identity<std::tuple<Fields...>>) noexcept -> bool {
    return (Payload<Fields>::variable || ...);
}

template<typename T>
struct Payload final {
    static constexpr auto fields = requires { carven_fields(static_cast<T*>(nullptr)); };
    static constexpr auto source_enum = runtime::hosting::detail::runtime_native_enum<T>
        && (std::is_enum_v<T> || requires { carven_enum_storage(static_cast<T*>(nullptr)); });
    static constexpr auto supported = []() consteval {
        if constexpr (fields) {
            return std::apply(
                [](auto... field) consteval {
                    return (
                        Payload<std::remove_cvref_t<
                            decltype(std::declval<const T&>().*field.second)>>::supported
                        && ...
                    );
                },
                carven_fields(static_cast<T*>(nullptr))
            );
        } else if constexpr (source_enum) {
            return std::apply(
                [](auto... item) consteval {
                    return (
                        supported_fields(
                            std::type_identity<
                                runtime::hosting::detail::NativeEnumArguments<decltype(item)>> {}
                        )
                        && ...
                    );
                },
                carven_cases(static_cast<T*>(nullptr))
            );
        } else {
            return std::is_arithmetic_v<T>;
        }
    }();
    static constexpr auto variable = []() consteval {
        if constexpr (fields) {
            return std::apply(
                [](auto... field) consteval {
                    return (
                        Payload<std::remove_cvref_t<
                            decltype(std::declval<const T&>().*field.second)>>::variable
                        || ...
                    );
                },
                carven_fields(static_cast<T*>(nullptr))
            );
        } else if constexpr (source_enum) {
            return std::apply(
                [](auto... item) consteval {
                    return (
                        variable_fields(
                            std::type_identity<
                                runtime::hosting::detail::NativeEnumArguments<decltype(item)>> {}
                        )
                        || ...
                    );
                },
                carven_cases(static_cast<T*>(nullptr))
            );
        } else {
            return false;
        }
    }();

    template<auto Measure>
    static auto case_work(const T& value) noexcept -> std::size_t {
        auto work = std::size_t(0);
        runtime::hosting::detail::visit_native_enum(
            value,
            [&](std::string_view, const auto& members) noexcept {
                std::apply(
                    [&](const auto&... member) noexcept {
                        ((work = sum_work(work, Measure(member))), ...);
                    },
                    members
                );
            }
        );
        return work;
    }

    static auto current(const T& value) noexcept -> std::size_t {
        if constexpr (fields) {
            auto work = std::size_t(0);
            std::apply(
                [&](auto... field) noexcept {
                    ((work = sum_work(
                          work,
                          Payload<std::remove_cvref_t<decltype(value.*field.second)>>::current(
                              value.*field.second
                          )
                      )),
                     ...);
                },
                carven_fields(static_cast<T*>(nullptr))
            );
            return work;
        } else if constexpr (source_enum && variable) {
            return case_work<[]<typename Member>(const Member& member) noexcept {
                return Payload<Member>::current(member);
            }>(value);
        }
        return 0;
    }

    static auto clone(const T& value) noexcept -> std::size_t {
        if constexpr (fields) {
            auto work = std::size_t(0);
            std::apply(
                [&](auto... field) noexcept {
                    ((work = sum_work(
                          work,
                          Payload<std::remove_cvref_t<decltype(value.*field.second)>>::clone(
                              value.*field.second
                          )
                      )),
                     ...);
                },
                carven_fields(static_cast<T*>(nullptr))
            );
            return work;
        } else if constexpr (source_enum && variable) {
            return case_work<[]<typename Member>(const Member& member) noexcept {
                return Payload<Member>::clone(member);
            }>(value);
        }
        return 0;
    }
};

template<>
struct Payload<runtime::String> final {
    static constexpr auto supported = true;
    static constexpr auto variable = true;

    static auto current(const runtime::String& value) noexcept -> std::size_t {
        return value.size();
    }

    static auto clone(const runtime::String& value) noexcept -> std::size_t { return value.size(); }
};

template<typename T>
struct Payload<runtime::Vector<T>> final {
    static constexpr auto supported = Payload<T>::supported;
    static constexpr auto variable = true;

    static auto current(const runtime::Vector<T>& value) noexcept -> std::size_t {
        auto work = value.capacity();
        for (const auto& element : value) {
            work = sum_work(work, Payload<T>::current(element));
        }
        return work;
    }

    static auto clone(const runtime::Vector<T>& value) noexcept -> std::size_t {
        auto work = value.size();
        for (const auto& element : value) {
            work = sum_work(work, Payload<T>::clone(element));
        }
        return work;
    }
};

// These carriers own only handles or scalar fields at this boundary. Reader's
// ordinary C++ copy intentionally shares its ReaderState; it does not reopen it.
#define CARVEN_SCALAR_PAYLOAD(Type)                                                                \
    template<>                                                                                     \
    struct Payload<Type> final {                                                                   \
        static constexpr auto supported = true;                                                    \
        static constexpr auto variable = false;                                                    \
        static auto current(const Type&) noexcept -> std::size_t { return 0; }                     \
        static auto clone(const Type&) noexcept -> std::size_t { return 0; }                       \
    }
CARVEN_SCALAR_PAYLOAD(fs::Reader);
CARVEN_SCALAR_PAYLOAD(fs::Temporary);
CARVEN_SCALAR_PAYLOAD(fs::OpenResult);
CARVEN_SCALAR_PAYLOAD(process::RunResult);
// Process handles and groups retain OS state. Copy shares that state, as Reader
// does; the platform's process bookkeeping is outside source-visible payload.
CARVEN_SCALAR_PAYLOAD(process::Handle);
CARVEN_SCALAR_PAYLOAD(process::Group);
// A copy holds the same queue. Sending transfers an already owned byte buffer.
CARVEN_SCALAR_PAYLOAD(channel::Handle);
#undef CARVEN_SCALAR_PAYLOAD

#define CARVEN_MEMBER_PAYLOAD(Type, Member)                                                        \
    template<>                                                                                     \
    struct Payload<Type> final {                                                                   \
        using MemberType = decltype(Type::Member);                                                 \
        static constexpr auto supported = Payload<MemberType>::supported;                          \
        static constexpr auto variable = Payload<MemberType>::variable;                            \
        static auto current(const Type& value) noexcept -> std::size_t {                           \
            return Payload<MemberType>::current(value.Member);                                     \
        }                                                                                          \
        static auto clone(const Type& value) noexcept -> std::size_t {                             \
            return Payload<MemberType>::clone(value.Member);                                       \
        }                                                                                          \
    }
CARVEN_MEMBER_PAYLOAD(fs::ReadResult, bytes);
CARVEN_MEMBER_PAYLOAD(channel::Result, bytes);
#undef CARVEN_MEMBER_PAYLOAD

// Only a closed set of operations can rely entirely on tasks of this evaluation.
// Unknown registrations must retain the possibility of external wakeups.
enum class WakeSource { External, Local };

template<auto Operation>
inline constexpr auto wake_source = WakeSource::External;

template<>
inline constexpr auto wake_source<&channel::send> = WakeSource::Local;
template<>
inline constexpr auto wake_source<&channel::receive> = WakeSource::Local;

// Operations touching variable visible payload need an explicit construction
// contract. These policies cover fresh results and transfer of existing backing;
// unsupported work is not inferred from constness or treated as zero.
template<auto Operation>
struct OperationWork final {
    static constexpr auto known = false;

    template<typename T>
    static auto measure(const T& value) noexcept -> std::size_t {
        return Payload<T>::current(value);
    }
};

struct FreshResult {
    static constexpr auto known = true;

    template<typename T>
    static auto measure(const T& value) noexcept -> std::size_t {
        return Payload<T>::current(value);
    }
};

#define CARVEN_FRESH_RESULT(Operation)                                                             \
    template<>                                                                                     \
    struct OperationWork<Operation> final : FreshResult {}
CARVEN_FRESH_RESULT(&fs::temporary_path);
CARVEN_FRESH_RESULT(&fs::read);
CARVEN_FRESH_RESULT(&fs::canonical);
CARVEN_FRESH_RESULT(&fs::resolve);
CARVEN_FRESH_RESULT(&fs::read_link);
CARVEN_FRESH_RESULT(&fs::signature);
CARVEN_FRESH_RESULT(&fs::content_revision);
CARVEN_FRESH_RESULT(&fs::single_link_path);
CARVEN_FRESH_RESULT(&fs::entries);
CARVEN_FRESH_RESULT(&fs::files);
CARVEN_FRESH_RESULT(&fs::native_files);
CARVEN_FRESH_RESULT(&process::arguments);
CARVEN_FRESH_RESULT(&process::executable);
CARVEN_FRESH_RESULT(&process::image_identity);
CARVEN_FRESH_RESULT(&process::find_executable);
CARVEN_FRESH_RESULT(&process::environment);
#undef CARVEN_FRESH_RESULT

#define CARVEN_TRANSFER_RESULT(Operation)                                                          \
    template<>                                                                                     \
    struct OperationWork<Operation> final {                                                        \
        static constexpr auto known = true;                                                        \
        template<typename T>                                                                       \
        static auto measure(const T&) noexcept -> std::size_t {                                    \
            return 0;                                                                              \
        }                                                                                          \
    }
CARVEN_TRANSFER_RESULT(&fs::OpenResult::take_reader);
CARVEN_TRANSFER_RESULT(&fs::ReadResult::take_bytes);
CARVEN_TRANSFER_RESULT(&fs::PathResult::take_path);
CARVEN_TRANSFER_RESULT(&fs::PathsResult::take_paths);
CARVEN_TRANSFER_RESULT(&process::TextResult::take_text);
CARVEN_TRANSFER_RESULT(&process::ArgumentsResult::take_arguments);
CARVEN_TRANSFER_RESULT(&channel::try_send);
CARVEN_TRANSFER_RESULT(&channel::try_receive);
CARVEN_TRANSFER_RESULT(&channel::receive);
CARVEN_TRANSFER_RESULT(&channel::take_bytes);
#undef CARVEN_TRANSFER_RESULT

} // namespace carven::standard::native
