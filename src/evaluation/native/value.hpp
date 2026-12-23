#pragma once

#include <carven/runtime/hosting/object.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace carven::runtime {

class String;

}

namespace carven::runtime::execution {

enum class Progress;

}

namespace carven::evaluation::native {

class Arguments;
class Completion;
class ProviderParameters;
class ResultTypes;
class Selected;
struct Entry;
struct TypeOperations;

using ObjectReference = carven::runtime::hosting::ObjectRef<void>;

struct OpaqueType final {
    std::string name;
    const void* identity;
    bool (*alive)(const ObjectReference&) noexcept;
    std::size_t (*work)(const ObjectReference&) noexcept;
};

// Copies of this handle retain a call-local borrow. Language Copy uses clone().
class Object final {
    ObjectReference reference;
    const TypeOperations* operations = nullptr;
    std::shared_ptr<const OpaqueType> opaque;

    template<typename T>
    static auto typed_operations() noexcept -> const TypeOperations&;

    template<typename T>
    static auto transfer(T&& value) noexcept -> Object;

    template<typename T>
    auto view() const noexcept -> const T*;

public:
    Object() noexcept = default;

    template<typename T>
    static auto own(T value) noexcept -> Object;

    static auto untyped(ObjectReference reference) noexcept -> Object;
    static auto seal(ObjectReference reference, std::shared_ptr<const OpaqueType> type) noexcept
        -> Object;

    template<typename T>
    auto get() const noexcept -> T* {
        return reference.template get<T>();
    }

    auto alive() const noexcept -> bool;
    auto matches_opaque(std::string_view name) const noexcept -> bool;
    auto opaque_name() const noexcept -> std::string_view;

    auto retain() const noexcept -> carven::runtime::hosting::ObjectRef<void> { return reference; }

    auto clone() const noexcept -> Object;
    auto payload_work() const noexcept -> std::size_t;
    auto clone_work() const noexcept -> std::size_t;
    auto kind() const noexcept -> std::uint8_t;
    auto width() const noexcept -> std::size_t;
    auto signed_integer() const noexcept -> bool;
    auto integer() const noexcept -> std::uint64_t;
    auto boolean() const noexcept -> bool;
    auto real() const noexcept -> double;
    auto real32() const noexcept -> float;
    auto text() const noexcept -> carven::runtime::String;
    auto take_text() noexcept -> carven::runtime::String;
    auto length() const noexcept -> std::size_t;
    auto capacity() const noexcept -> std::size_t;
    auto byte_at(std::size_t index) const noexcept -> std::uint8_t;
    auto text_at(std::size_t index) const noexcept -> carven::runtime::String;
    auto take_source_field(std::size_t index) noexcept -> Object;
    auto source_case() const noexcept -> std::size_t;
};

// Copies retain one cold action. After its first advance the owning thread
// must complete it or cancel and drain it before releasing the last handle.
class Pending final {
public:
    using Progress = carven::runtime::execution::Progress;

    struct Action;

private:
    friend class Selected;
    std::shared_ptr<Action> action;
    bool static_allowed = false;

public:
    explicit Pending(std::shared_ptr<Action> action) noexcept;
    auto advance() noexcept -> Progress;
    auto poll() noexcept -> Progress;
    auto static_execution() const noexcept -> bool { return static_allowed; }
    auto external_wakeup() const noexcept -> bool;
    auto wait(std::optional<std::int64_t> deadline = std::nullopt) noexcept -> bool;
    auto wait_until(bool limited, std::int64_t deadline) noexcept -> bool;
    auto cancel() noexcept -> void;
    auto take_completion(std::size_t allowance = std::numeric_limits<std::size_t>::max()) noexcept
        -> Completion;
    auto finish() noexcept -> Completion;
};

struct InputWaiters;

class InputQueue final {
    std::shared_ptr<InputWaiters> waiters;

public:
    InputQueue() noexcept;
    auto read(std::uint8_t mode, std::size_t limit, std::size_t allowance) const noexcept
        -> Pending;
};

auto input_queue() noexcept -> InputQueue;
auto timer(std::int64_t deadline) noexcept -> Pending;
auto monotonic() noexcept -> std::int64_t;

static_assert(sizeof(Pending) <= sizeof(Object));
static_assert(alignof(Pending) <= alignof(Object));

enum class CatalogMode { Standard, NoEnvironment, ProjectQuery };

class Catalog final {
    std::shared_ptr<const std::vector<Entry>> entries;
    std::shared_ptr<const std::vector<std::shared_ptr<const OpaqueType>>> opaque_types;
    CatalogMode mode = CatalogMode::Standard;

    auto find_opaque(std::string_view name) const noexcept -> std::shared_ptr<const OpaqueType>;

public:
    Catalog() noexcept = default;
    explicit Catalog(std::vector<Entry> entries, bool allow_environment = true) noexcept;
    explicit Catalog(std::vector<Entry> entries, CatalogMode mode) noexcept;
    Catalog(
        std::vector<Entry> entries,
        bool allow_environment,
        std::vector<std::shared_ptr<const OpaqueType>> opaque_types
    ) noexcept;
    auto empty() const noexcept -> bool;
    auto opaque_text(std::string_view name, carven::runtime::String text) const noexcept -> Object;
    auto opaque_value(std::string_view name, const Object& value) const noexcept -> Object;

    auto permits_environment_effects() const noexcept -> bool {
        return mode != CatalogMode::NoEnvironment;
    }

    auto permits_ambient_effects() const noexcept -> bool {
        return mode == CatalogMode::Standard;
    }

    auto resolve(
        std::uint8_t kind,
        std::string_view name,
        std::uint8_t result_kind,
        std::size_t result_width,
        bool result_signed,
        std::string_view result_name,
        const ResultTypes& result_types,
        const Arguments& arguments
    ) const noexcept -> Selected;
    auto accepts_provider(
        std::string_view name,
        std::string_view signature,
        const ProviderParameters& parameters,
        std::uint8_t result_kind,
        std::size_t result_width,
        bool result_signed,
        const ResultTypes& result,
        const ResultTypes& failure,
        bool asynchronous
    ) const noexcept -> bool;
    auto resolve_provider(
        std::string_view name,
        std::string_view signature,
        std::uint8_t result_kind,
        std::size_t result_width,
        bool result_signed,
        const Arguments& arguments,
        bool asynchronous
    ) const noexcept -> Selected;
};

auto standard_catalog(CatalogMode mode = CatalogMode::Standard) noexcept -> Catalog;
auto empty() noexcept -> Object;

} // namespace carven::evaluation::native
