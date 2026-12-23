#pragma once

#include "value.hpp"

#include <carven/runtime/collection/vector.hpp>
#include <carven/runtime/text/value.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace carven::evaluation::native {

inline constexpr auto cold_kind = std::uint8_t(4);
inline constexpr auto provider_kind = std::uint8_t(5);

inline constexpr auto tuple_kind = std::uint8_t(9);
inline constexpr auto record_kind = std::uint8_t(10);
inline constexpr auto enum_kind = std::uint8_t(11);
inline constexpr auto case_kind = std::uint8_t(12);
inline constexpr auto vector_kind = std::uint8_t(13);
inline constexpr auto numeric_kind = std::uint8_t(14);
inline constexpr auto real32_kind = std::uint8_t(15);
inline constexpr auto opaque_kind = std::uint8_t(16);

struct CarrierType final {
    const void* identity;
    std::uint8_t kind;
    std::size_t width;
    bool signed_integer;
    const CarrierType* elements = nullptr;
    std::size_t arity = 0;
    std::string_view source_name {};
    std::string_view label {};
    Object (*construct)(Arguments&, std::size_t, std::size_t) noexcept = nullptr;
    std::uint64_t discriminant = 0;

    auto child(std::size_t index) const noexcept -> CarrierType;
    auto source_value(Arguments& fields, std::size_t selected) const noexcept -> Object;
    auto source_value(Arguments& fields, std::size_t selected, std::size_t capacity) const noexcept
        -> Object;
};

// The checked tuple or Source shape belongs to a single invocation.
class ResultTypes final {
    struct Leaf final {
        std::uint8_t kind;
        std::size_t width;
        bool signed_integer;
        carven::runtime::String name;
        carven::runtime::String label;
        std::size_t arity;
        std::uint64_t discriminant;

        auto operator==(const Leaf&) const noexcept -> bool = default;
    };

    std::vector<Leaf> elements;
    std::vector<ResultTypes> failures;
    bool internal = false;

    friend class Catalog;

public:
    auto require_contract() noexcept -> void { internal = true; }
    auto requires_contract() const noexcept -> bool { return internal; }
    auto matches_source(const CarrierType& root) const noexcept -> bool;
    auto same_source(const ResultTypes& other) const noexcept -> bool;
    auto add_failure(ResultTypes proof) noexcept -> void;

    auto add(
        std::uint8_t kind,
        std::size_t width,
        bool signed_integer,
        std::string_view name
    ) noexcept -> void;

    auto add_source(
        std::uint8_t kind,
        std::size_t width,
        bool signed_integer,
        std::string_view name,
        std::string_view label,
        std::size_t arity
    ) noexcept -> void;

    auto add_numeric_case(std::string_view label, std::uint64_t discriminant) noexcept -> void;
};

struct Argument final {
    Object object;
    std::uint8_t access;
    bool native;
};

class Arguments final {
    friend class Selected;
    std::vector<Argument> values;
    std::vector<std::pair<std::size_t, ResultTypes>> sources;
    std::size_t allowance = std::numeric_limits<std::size_t>::max();

public:
    auto construction_allowance() const noexcept -> std::size_t { return allowance; }

    auto add(Object object, std::uint8_t access, bool native) noexcept -> void;
    auto add_source(ResultTypes type) noexcept -> void;
    auto source_at(std::size_t index) const noexcept -> const ResultTypes*;

    auto has_sources() const noexcept -> bool { return !sources.empty(); }

    auto fill_source(std::size_t index, Object value) noexcept -> void;

    auto size() const noexcept -> std::size_t { return values.size(); }

    auto at(std::size_t index) const noexcept -> const Argument& { return values[index]; }
};

// Result extraction only needs an opaque completion reference at the Source
// layout boundary. Native invocation and wait own the complete type.
auto take_completion_value(Completion& completion) noexcept -> Object;
auto take_completion_element(Completion& completion, std::size_t index) noexcept -> Object;

struct Pending::Action {
    virtual ~Action() noexcept = default;
    virtual auto advance() noexcept -> Progress = 0;
    virtual auto poll() noexcept -> Progress { return advance(); }
    virtual auto external_wakeup() const noexcept -> bool { return true; }
    virtual auto wait(std::optional<std::int64_t> deadline) noexcept -> bool = 0;
    virtual auto cancel() noexcept -> void = 0;
    virtual auto take_completion(std::size_t allowance) noexcept -> Completion = 0;
};

class ProviderParameters final {
    struct Parameter final {
        std::uint8_t kind;
        std::size_t width;
        bool signed_integer;
        std::uint8_t access;
        std::string native_name {};
        const void* native_type = nullptr;

        auto operator==(const Parameter& other) const noexcept -> bool {
            return kind == other.kind && width == other.width
                && signed_integer == other.signed_integer && access == other.access
                && native_name == other.native_name;
        }
    };

    std::vector<Parameter> parameters;

public:
    auto add(
        std::uint8_t kind,
        std::size_t width,
        bool signed_integer,
        std::uint8_t access
    ) noexcept -> void;
    auto add_native(
        std::string_view name,
        std::uint8_t access,
        const void* identity = nullptr
    ) noexcept -> void;
    auto operator==(const ProviderParameters&) const noexcept -> bool = default;
    auto matches(const Arguments& arguments) const noexcept -> bool;
};

struct Provider final {
    ProviderParameters parameters;
    CarrierType result;
    ResultTypes result_proof;
    ResultTypes failure;
    Pending (*construct)(std::shared_ptr<const void>, const Arguments&) noexcept;
    std::shared_ptr<const OpaqueType> opaque_result;
};

auto provider_parameters() noexcept -> ProviderParameters;

class Selected final {
    std::shared_ptr<const std::vector<Entry>> catalog;
    const Entry* entry = nullptr;
    std::vector<std::size_t> failure_indices;
    carven::runtime::String error;

    friend class Catalog;

public:
    auto available() const noexcept -> bool { return entry != nullptr; }

    auto message() const noexcept -> std::string_view { return error.as_str(); }

    auto static_execution() const noexcept -> bool;
    auto environment_effects() const noexcept -> bool;
    auto blocks_reuse() const noexcept -> bool;
    auto input_work(const Arguments& arguments) const noexcept -> std::size_t;
    auto parameter(std::size_t index) const noexcept -> CarrierType;
    auto inputs_ready(const Arguments& arguments) const noexcept -> bool;
    auto invoke(const Arguments& arguments) const noexcept -> Completion;
    auto invoke_captured(
        Arguments arguments,
        bool record_output,
        bool live_output,
        std::size_t construction_limit
    ) const noexcept -> Completion;
    auto construct(const Arguments& arguments) const noexcept -> Pending;
};

auto arguments() noexcept -> Arguments;
auto result_types() noexcept -> ResultTypes;
auto integer(std::uint64_t bits, std::size_t width, bool is_signed) noexcept -> Object;
auto size(std::uint64_t bits) noexcept -> Object;
auto signed_size(std::uint64_t bits) noexcept -> Object;
auto boolean(bool value) noexcept -> Object;
auto real(double value) noexcept -> Object;
auto real32(float value) noexcept -> Object;
auto text(carven::runtime::String value) noexcept -> Object;
auto bytes(carven::runtime::Vector<std::uint8_t> value) noexcept -> Object;
auto texts(carven::runtime::Vector<carven::runtime::String> value) noexcept -> Object;

} // namespace carven::evaluation::native
