#include "value.hpp"
#include "provider_value.hpp"

#include "../../../src/evaluation/native/shape.hpp"

#include <carven/runtime/hosting/enumeration.hpp>
#include <carven/runtime/hosting/service.hpp>
#include <carven/runtime/text/string.hpp>
#include <carven/runtime/text/utf8.hpp>

#include <bit>

namespace carven::hosting::detail {

namespace {

using Native = carven::evaluation::native::Object;
using carven::api::evaluation::value::tape::EnumValue;
using carven::api::evaluation::value::tape::RecordValue;
using carven::api::evaluation::value::tape::Scalar;
using carven::api::evaluation::value::tape::ScalarKind;
using carven::runtime::String;
using carven::runtime::Vector;
using Bytes = Vector<std::uint8_t>;

constexpr auto scalar_case = enum_case<"Scalar", Atom>();
constexpr auto text_case = enum_case<"Text", Atom>();
constexpr auto bytes_case = enum_case<"Bytes", Atom>();
constexpr auto record_case = enum_case<"Record", Atom>();
constexpr auto sequence_case = enum_case<"Sequence", Atom>();
constexpr auto enumeration_case = enum_case<"Enum", Atom>();
constexpr auto native_case = enum_case<"Native", Atom>();

auto scalar_argument(const HostValue& argument) noexcept -> std::optional<Scalar> {
    return std::visit(
        [](const auto& value) noexcept -> std::optional<Scalar> {
            using Value = std::remove_cvref_t<decltype(value)>;
            constexpr auto kind = [] {
                if constexpr (std::same_as<Value, bool>) {
                    return ScalarKind::Boolean;
                }
                if constexpr (std::same_as<Value, std::int32_t>) {
                    return ScalarKind::I32;
                }
                if constexpr (std::same_as<Value, std::uint8_t>) {
                    return ScalarKind::U8;
                }
                if constexpr (std::same_as<Value, std::int64_t>) {
                    return ScalarKind::Signed;
                }
                if constexpr (std::same_as<Value, std::uint64_t>) {
                    return ScalarKind::Unsigned;
                }
                return ScalarKind::Unsupported;
            }();
            if constexpr (kind == ScalarKind::Unsupported) {
                return std::nullopt;
            } else {
                auto result = Scalar {};
                field<"kind">(result) = kind;
                field<"bits">(result) = static_cast<std::uint64_t>(value);
                return result;
            }
        },
        argument
    );
}

auto scalar_result(const Scalar& value) noexcept -> std::optional<HostValue> {
    const auto bits = field<"bits">(value);
    switch (field<"kind">(value)) {
        case ScalarKind::Void:    return HostValue(std::monostate {});
        case ScalarKind::Boolean: return HostValue(bits != 0);
        case ScalarKind::I32:
            return HostValue(std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(bits)));
        case ScalarKind::U8:          return HostValue(static_cast<std::uint8_t>(bits));
        case ScalarKind::Signed:      return HostValue(std::bit_cast<std::int64_t>(bits));
        case ScalarKind::Unsigned:    return HostValue(bits);
        case ScalarKind::Unsupported: break;
    }
    return std::nullopt;
}

auto atom_argument(const HostValue& argument, HostLimits& limits, std::size_t depth) noexcept
    -> std::expected<Atom, HostError> {
    namespace codec = carven::runtime::hosting::detail;
    if (const auto* text = std::get_if<std::string>(&argument)) {
        const auto error = codec::native_text_error(
            *text,
            limits.byte_work,
            limits.value_bytes,
            carven::runtime::utf8_is_valid
        );
        if (!error.empty()) {
            return std::unexpected(hosting_error(HostErrorKind::Arguments, std::string(error)));
        }
        return text_case.second(String::from_str(*text));
    }
    if (const auto* bytes = std::get_if<Bytes>(&argument)) {
        if (!bytes->empty() && limits.value_depth == depth) {
            return std::unexpected(
                hosting_error(HostErrorKind::Arguments, "hosted value exceeds its nesting limit")
            );
        }
        const auto error =
            codec::native_bytes_error(bytes->size(), limits.byte_work, limits.value_bytes);
        if (!error.empty()) {
            return std::unexpected(hosting_error(HostErrorKind::Arguments, std::string(error)));
        }
        return bytes_case.second(*bytes);
    }
    if (const auto* native = std::get_if<HostObjectRef>(&argument)) {
        if (!native->alive()) {
            return std::unexpected(
                hosting_error(HostErrorKind::Arguments, "hosted argument has an expired native owner")
            );
        }
        if (const auto* text = native->get<std::string>()) {
            const auto error = codec::native_text_error(
                *text,
                limits.byte_work,
                limits.value_bytes,
                carven::runtime::utf8_is_valid
            );
            if (!error.empty()) {
                return std::unexpected(hosting_error(HostErrorKind::Arguments, std::string(error)));
            }
        }
        return native_case.second(Native::untyped(*native));
    }
    if (const auto scalar = scalar_argument(argument)) {
        return scalar_case.second(*scalar);
    }
    return std::unexpected(hosting_error(HostErrorKind::Arguments, "unsupported hosted argument"));
}

} // namespace

auto append_argument(const HostValue& value, HostLimits& limits, Atoms& atoms) noexcept
    -> std::expected<void, HostError> {
    namespace codec = carven::runtime::hosting::detail;
    const auto aggregate =
        codec::AggregateBudget(limits.aggregate_work, limits.value_elements, true);

    struct Input {
        const HostValue* value;
        std::size_t depth;
    };

    auto pending = std::vector<Input> {{&value, 0}};
    while (!pending.empty()) {
        const auto input = pending.back();
        pending.pop_back();
        const auto* record = std::get_if<HostRecord>(input.value);
        const auto* enumeration = std::get_if<HostEnum>(input.value);
        const auto* sequence =
            enumeration ? &enumeration->payload : std::get_if<std::vector<HostValue>>(input.value);
        if (!record && !sequence) {
            auto atom = atom_argument(*input.value, limits, input.depth);
            if (!atom) {
                return std::unexpected(std::move(atom.error()));
            }
            atoms.push(std::move(*atom));
            continue;
        }
        const auto count = record ? record->fields.size() : sequence->size();
        const auto error = codec::native_elements_error(count, limits.aggregate_work);
        if (!error.empty()) {
            return std::unexpected(hosting_error(HostErrorKind::Arguments, std::string(error)));
        }
        if (count != 0 && input.depth == limits.value_depth) {
            return std::unexpected(
                hosting_error(HostErrorKind::Arguments, "hosted value exceeds its nesting limit")
            );
        }
        if (record) {
            auto names = Vector<String>();
            names.reserve(count);
            for (const auto& field : record->fields) {
                names.push(String::from_str(field.name));
            }
            auto value = RecordValue {};
            field<"module">(value) = String::from_str(record->module_path);
            field<"name">(value) = String::from_str(record->name);
            field<"fields">(value) = std::move(names);
            atoms.push(record_case.second(std::move(value)));
            for (auto index = count; index != 0; --index) {
                pending.push_back({&record->fields[index - 1].value, input.depth + 1});
            }
        } else {
            if (enumeration) {
                auto value = EnumValue {};
                field<"module">(value) = String::from_str(enumeration->module_path);
                field<"name">(value) = String::from_str(enumeration->name);
                field<"member">(value) = String::from_str(enumeration->case_name);
                field<"count">(value) = count;
                atoms.push(enumeration_case.second(std::move(value)));
            } else {
                atoms.push(sequence_case.second(count));
            }
            for (auto index = count; index != 0; --index) {
                pending.push_back({&(*sequence)[index - 1], input.depth + 1});
            }
        }
    }
    return {};
}

auto provider_value(const HostValue& value, HostLimits& limits) noexcept
    -> std::expected<Native, HostError> {
    auto atoms = Atoms();
    if (auto encoded = append_argument(value, limits, atoms); !encoded) {
        return std::unexpected(std::move(encoded.error()));
    }
    return Native::own(std::move(atoms));
}

auto value_result(Atoms&& atoms) noexcept -> std::optional<HostValue> {
    auto pending = std::vector<HostValue>();
    auto* begin = atoms.begin();
    for (auto index = atoms.size(); index != 0; --index) {
        auto value = std::optional<HostValue>();
        const auto visited = carven::runtime::hosting::detail::visit_native_enum(
            std::move(begin[index - 1]),
            [&](std::string_view, auto&& payload) {
                auto&& item = std::get<0>(std::forward<decltype(payload)>(payload));
                using Item = std::remove_cvref_t<decltype(item)>;
                if constexpr (std::same_as<Item, Scalar>) {
                    value = scalar_result(item);
                } else if constexpr (std::same_as<Item, String>) {
                    value.emplace(std::move(item).into_utf8());
                } else if constexpr (std::same_as<Item, Bytes>) {
                    value.emplace(std::move(item));
                } else if constexpr (std::same_as<Item, Native>) {
                    if (item.opaque_name().empty() || !item.matches_opaque(item.opaque_name())) {
                        return;
                    }
                    if (const auto* text = item.template get<std::string>()) {
                        value.emplace(*text);
                    } else {
                        value.emplace(item.retain());
                    }
                } else if constexpr (std::same_as<Item, RecordValue>) {
                    auto& names = field<"fields">(item);
                    if (names.size() > pending.size()) {
                        return;
                    }
                    auto record = HostRecord {
                        .module_path = std::move(field<"module">(item)).into_utf8(),
                        .name = std::move(field<"name">(item)).into_utf8(),
                        .fields = {}
                    };
                    record.fields.reserve(names.size());
                    for (auto& name : names) {
                        record.fields.push_back(
                            {std::move(name).into_utf8(), std::move(pending.back())}
                        );
                        pending.pop_back();
                    }
                    value.emplace(std::move(record));
                } else if constexpr (std::same_as<Item, std::size_t>
                                     || std::same_as<Item, EnumValue>) {
                    const auto count = [&] {
                        if constexpr (std::same_as<Item, EnumValue>) {
                            return field<"count">(item);
                        } else {
                            return item;
                        }
                    }();
                    if (count > pending.size()) {
                        return;
                    }
                    auto children = std::vector<HostValue>();
                    children.reserve(count);
                    for (auto child = 0uz; child < count; ++child) {
                        children.push_back(std::move(pending.back()));
                        pending.pop_back();
                    }
                    if constexpr (std::same_as<Item, EnumValue>) {
                        value.emplace(
                            HostEnum {
                                std::move(field<"module">(item)).into_utf8(),
                                std::move(field<"name">(item)).into_utf8(),
                                std::move(field<"member">(item)).into_utf8(),
                                std::move(children)
                            }
                        );
                    } else {
                        value.emplace(std::move(children));
                    }
                }
            }
        );
        if (!visited || !value) {
            return std::nullopt;
        }
        pending.push_back(std::move(*value));
    }
    if (pending.size() != 1) {
        return std::nullopt;
    }
    return std::move(pending.back());
}

} // namespace carven::hosting::detail
