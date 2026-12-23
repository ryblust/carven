#pragma once

#include "execution.hpp"

#include <carven/runtime/hosting/enumeration.hpp>
#include <carven/std/providers/ownership.hpp>

#include <array>
#include <cassert>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

namespace carven::standard::native {

// Hosting's value tape carries these boxes as opaque leaves.
template<>
struct Payload<carven::evaluation::native::Object> final {
    using Object = carven::evaluation::native::Object;

    static constexpr auto supported = true;
    static constexpr auto variable = true;

    static auto current(const Object& value) noexcept -> std::size_t {
        return value.payload_work();
    }

    static auto clone(const Object& value) noexcept -> std::size_t {
        return value.clone_work();
    }
};

} // namespace carven::standard::native

namespace carven::evaluation::native {

template<typename T>
auto carrier_type() noexcept -> CarrierType;

namespace detail {

template<typename T>
auto construct_source(Arguments& fields, std::size_t selected, std::size_t capacity) noexcept
    -> Object;

template<typename T>
constexpr auto source_record = requires {
    carven_type_name(static_cast<T*>(nullptr));
    carven_fields(static_cast<T*>(nullptr));
};

template<typename T>
constexpr auto source_enum = requires {
    carven_type_name(static_cast<T*>(nullptr));
    carven_cases(static_cast<T*>(nullptr));
    carven_enum_storage(static_cast<T*>(nullptr));
};

template<typename T>
constexpr auto source_numeric = std::is_enum_v<T> && requires {
    carven_type_name(static_cast<T*>(nullptr));
    carven_cases(static_cast<T*>(nullptr));
};

template<typename T>
struct SourceVector {
    static constexpr auto supported = false;
};

template<typename Element>
struct SourceVector<carven::runtime::Vector<Element>> {
    static constexpr auto supported = true;
    using Value = Element;
};

template<typename T>
auto vector_shape() noexcept -> CarrierType {
    using Element = typename SourceVector<T>::Value;
    constexpr auto kind = std::same_as<Element, std::uint8_t> ? 4
        : std::same_as<Element, carven::runtime::String> ? 5
        : vector_kind;
    static const auto element = carrier_type<Element>();
    return {
        carven::runtime::hosting::detail::type_key<T>(), kind, sizeof(T) * 8, false,
        &element, 1, {}, {}, &construct_source<T>
    };
}

template<typename T>
const auto& numeric_cases() noexcept {
    static const auto values = std::apply(
        [](auto... item) noexcept {
            return std::array<T, sizeof...(item)> {item.second...};
        },
        carven_cases(static_cast<T*>(nullptr))
    );
    return values;
}

template<typename T>
auto numeric_shape() noexcept -> CarrierType {
    using Underlying = std::underlying_type_t<T>;
    using Unsigned = std::make_unsigned_t<Underlying>;
    static const auto members = std::apply(
        [](auto... item) noexcept {
            return std::array<CarrierType, sizeof...(item)> {
                CarrierType {nullptr, case_kind, 0, false, nullptr, 0, {}, item.first, nullptr,
                             static_cast<Unsigned>(item.second)}...
            };
        },
        carven_cases(static_cast<T*>(nullptr))
    );
    return {
        carven::runtime::hosting::detail::type_key<T>(), numeric_kind,
        sizeof(Underlying) * 8, std::is_signed_v<Underlying>,
        members.data(), members.size(), carven_type_name(static_cast<T*>(nullptr)),
        {}, &construct_source<T>
    };
}

inline auto label(CarrierType shape, std::string_view name) noexcept -> CarrierType {
    shape.label = name;
    return shape;
}

template<typename T>
auto record_shape() noexcept -> CarrierType {
    const auto fields = carven_fields(static_cast<T*>(nullptr));
    static const auto members = std::apply(
        [](auto... field) noexcept {
            return std::array<CarrierType, sizeof...(field)> {
                label(carrier_type<std::remove_cvref_t<
                          decltype(std::declval<const T&>().*field.second)>>(), field.first)...
            };
        },
        fields
    );
    return {
        carven::runtime::hosting::detail::type_key<T>(), record_kind, 0, false,
        members.data(), members.size(), carven_type_name(static_cast<T*>(nullptr)),
        {}, &construct_source<T>
    };
}

template<typename... Fields>
auto case_shape(std::type_identity<std::tuple<Fields...>>, std::string_view name) noexcept
    -> CarrierType {
    static const std::array<CarrierType, sizeof...(Fields)> members {carrier_type<Fields>()...};
    return {nullptr, case_kind, 0, false, members.data(), members.size(), {}, name};
}

template<typename T>
auto enum_shape() noexcept -> CarrierType {
    const auto cases = carven_cases(static_cast<T*>(nullptr));
    static const auto members = std::apply(
        [](auto... item) noexcept {
            return std::array<CarrierType, sizeof...(item)> {
                case_shape(
                    std::type_identity<
                        carven::runtime::hosting::detail::NativeEnumArguments<decltype(item)>> {},
                    item.first
                )...
            };
        },
        cases
    );
    return {
        carven::runtime::hosting::detail::type_key<T>(), enum_kind, 0, false,
        members.data(), members.size(), carven_type_name(static_cast<T*>(nullptr)),
        {}, &construct_source<T>
    };
}

template<typename T, typename Consumer>
auto visit_source_field(T& value, std::size_t index, const Consumer& consume) noexcept -> void {
    using Value = std::remove_cv_t<T>;
    if constexpr (source_record<Value>) {
        std::apply(
            [&](auto... field) noexcept {
                auto position = std::size_t(0);
                [[maybe_unused]] const auto visit = [&](auto member) noexcept {
                    if (position++ == index) consume(value.*member.second);
                };
                (visit(field), ...);
            },
            carven_fields(static_cast<Value*>(nullptr))
        );
    } else if constexpr (source_enum<Value>) {
        carven::runtime::hosting::detail::visit_native_enum(
            value,
            [&](std::string_view, auto&& fields) noexcept {
                std::apply(
                    [&](auto&... field) noexcept {
                        auto position = std::size_t(0);
                        [[maybe_unused]] const auto visit = [&](auto& element) noexcept {
                            if (position++ == index) consume(element);
                        };
                        (visit(field), ...);
                    },
                    fields
                );
            }
        );
    }
}

} // namespace detail

template<typename T>
auto carrier_type() noexcept -> CarrierType {
    if constexpr (std::is_void_v<T>) {
        return {nullptr, 7, 0, false};
    } else if constexpr (detail::source_record<T>) {
        return detail::record_shape<T>();
    } else if constexpr (detail::source_enum<T>) {
        return detail::enum_shape<T>();
    } else if constexpr (detail::source_numeric<T>) {
        return detail::numeric_shape<T>();
    } else if constexpr (detail::SourceVector<T>::supported) {
        return detail::vector_shape<T>();
    } else {
        constexpr auto kind = []() consteval -> std::uint8_t {
            if constexpr (std::same_as<T, bool>) {
                return 2;
            } else if constexpr (std::is_integral_v<T>) {
                return 1;
            } else if constexpr (std::same_as<T, carven::runtime::String>) {
                return 3;
            } else if constexpr (std::same_as<T, double>) {
                return 6;
            } else if constexpr (std::same_as<T, float>) {
                return real32_kind;
            } else {
                return 0;
            }
        }();
        return {
            carven::runtime::hosting::detail::type_key<T>(),
            kind,
            sizeof(T) * 8,
            std::is_integral_v<T> && std::is_signed_v<T>
        };
    }
}

struct TypeOperations final {
    Object (*clone)(const Object&) noexcept;
    std::size_t (*payload_work)(const Object&) noexcept;
    std::size_t (*clone_work)(const Object&) noexcept;
    CarrierType carrier;
    Object (*take_source_field)(Object&, std::size_t) noexcept;
    std::size_t (*source_case)(const Object&) noexcept;
    std::size_t (*sequence_size)(const Object&, bool) noexcept;
};

template<typename T>
auto Object::view() const noexcept -> const T* {
    if (!operations || operations->carrier.identity != carven::runtime::hosting::detail::type_key<T>()) {
        return nullptr;
    }
    if (const auto* owned = get<T>()) return owned;
    const auto* frozen = reference.template get<const T*>();
    return frozen == nullptr ? nullptr : *frozen;
}

template<typename T>
auto Object::own(T value) noexcept -> Object {
    auto result = Object();
    result.reference = carven::runtime::hosting::ObjectRef<void>::own(std::move(value));
    result.operations = &typed_operations<T>();
    return result;
}

template<typename T>
auto Object::transfer(T&& value) noexcept -> Object {
    using Carrier = std::remove_reference_t<T>;
    if constexpr (std::is_const_v<Carrier>) {
        auto result = Object();
        // The reference is a view of immutable program-lifetime backing.
        result.reference = carven::runtime::hosting::ObjectRef<void>::own(std::addressof(value));
        result.operations = &typed_operations<std::remove_const_t<Carrier>>();
        return result;
    } else {
        return Object::own(std::forward<T>(value));
    }
}

template<typename T>
auto Object::typed_operations() noexcept -> const TypeOperations& {
    static_assert(carven::standard::native::Payload<T>::supported);
    static_assert(
        std::is_nothrow_copy_constructible_v<T>
        && std::is_nothrow_move_constructible_v<T>
        && std::is_nothrow_destructible_v<T>
    );
    static const TypeOperations operations {
        [](const Object& value) noexcept { return Object::own<T>(*value.view<T>()); },
        [](const Object& value) noexcept {
            return carven::standard::native::Payload<T>::current(*value.view<T>());
        },
        [](const Object& value) noexcept {
            return carven::standard::native::Payload<T>::clone(*value.view<T>());
        },
        carrier_type<T>(),
        [](Object& value, std::size_t index) noexcept {
            const auto project = [&]<typename Carrier>(Carrier& carrier) noexcept -> Object {
                if constexpr (detail::SourceVector<T>::supported) {
                    if (index >= carrier.size()) return {};
                    const auto site = carven::runtime::SourceSite::native();
                    if constexpr (std::is_const_v<Carrier>) {
                        return Object::transfer(carrier.at(index, site));
                    } else {
                        return carrier.transfer_element(index, site, [](auto&& element) noexcept {
                            return Object::transfer(std::forward<decltype(element)>(element));
                        });
                    }
                } else {
                    auto result = Object();
                    detail::visit_source_field(carrier, index, [&](auto& field) noexcept {
                        if constexpr (std::is_const_v<Carrier>) {
                            result = Object::transfer(field);
                        } else {
                            result = Object::own(std::move(field));
                        }
                    });
                    return result;
                }
            };
            if (auto* owner = value.get<T>()) return project(*owner);
            return project(*value.view<T>());
        },
        [](const Object& value) noexcept {
            if constexpr (detail::source_enum<T>) {
                return ((*value.view<T>()).*carven_enum_storage(static_cast<T*>(nullptr))).index();
            } else if constexpr (detail::source_numeric<T>) {
                const auto& cases = detail::numeric_cases<T>();
                const auto active = *value.view<T>();
                for (std::size_t index = 0; index < cases.size(); ++index) {
                    if (cases[index] == active) return index;
                }
            }
            return static_cast<std::size_t>(-1);
        },
        [](const Object& value, bool capacity) noexcept -> std::size_t {
            if constexpr (detail::SourceVector<T>::supported) {
                const auto& sequence = *value.view<T>();
                return capacity ? sequence.capacity() : sequence.size();
            }
            assert(false);
            return 0;
        }
    };
    return operations;
}

namespace detail {

template<typename Owner, typename Field>
using SourceMember = std::remove_cvref_t<
    decltype(std::declval<const Owner&>().*std::declval<Field>().second)>;

template<typename Owner, typename Descriptors, std::size_t... Fields>
auto construct_record(Arguments& fields, std::index_sequence<Fields...>) noexcept -> Object {
    static_assert(std::is_aggregate_v<Owner>);
    if (fields.size() != sizeof...(Fields)) {
        return {};
    }
    if (!(fields.at(Fields).object.get<
              SourceMember<Owner, std::tuple_element_t<Fields, Descriptors>>>() && ...)) {
        return {};
    }
    return Object::own(Owner {
        std::move(*fields.at(Fields).object.get<
            SourceMember<Owner, std::tuple_element_t<Fields, Descriptors>>>())...
    });
}

template<typename Enum, typename... Field, std::size_t... Fields>
auto construct_case(
    Enum (*factory)(Field...) noexcept,
    Arguments& fields,
    std::index_sequence<Fields...>
) noexcept -> Object {
    if (fields.size() != sizeof...(Field) || !(fields.at(Fields).object.get<Field>() && ...)) {
        return {};
    }
    return Object::own(factory(std::move(*fields.at(Fields).object.get<Field>())...));
}

template<typename T>
auto construct_source(Arguments& fields, std::size_t selected, std::size_t capacity) noexcept
    -> Object {
    if constexpr (source_record<T>) {
        if constexpr (std::is_aggregate_v<T>) {
            using Descriptors = decltype(carven_fields(static_cast<T*>(nullptr)));
            if (selected == 0) {
                return construct_record<T, Descriptors>(
                    fields, std::make_index_sequence<std::tuple_size_v<Descriptors>> {}
                );
            }
        }
        return {};
    } else if constexpr (SourceVector<T>::supported) {
        using Element = typename SourceVector<T>::Value;
        if (selected != 0 || capacity < fields.size() || !T::can_reserve(capacity)) {
            return {};
        }
        for (std::size_t index = 0; index < fields.size(); ++index) {
            if (!fields.at(index).object.get<Element>()) {
                return {};
            }
        }
        auto value = T::with_capacity(capacity);
        if (value.capacity() != capacity) return {};
        for (std::size_t index = 0; index < fields.size(); ++index) {
            value.push(std::move(*fields.at(index).object.get<Element>()));
        }
        return Object::own(std::move(value));
    } else if constexpr (source_numeric<T>) {
        const auto& cases = numeric_cases<T>();
        return fields.size() == 0 && selected < cases.size() ? Object::own(cases[selected]) : Object();
    } else {
        static_assert(source_enum<T>);
        const auto cases = carven_cases(static_cast<T*>(nullptr));
        return [&]<std::size_t... Cases>(std::index_sequence<Cases...>) noexcept {
            auto result = Object();
            const auto visit = [&]<std::size_t Index>() noexcept -> bool {
                if (selected != Index) {
                    return false;
                }
                const auto& item = std::get<Index>(cases);
                using Case = std::remove_cvref_t<decltype(item)>;
                using Fields = carven::runtime::hosting::detail::NativeEnumArguments<Case>;
                result = construct_case(
                    item.second, fields, std::make_index_sequence<std::tuple_size_v<Fields>> {}
                );
                return true;
            };
            (void)(visit.template operator()<Cases>() || ...);
            return result;
        }(std::make_index_sequence<std::tuple_size_v<decltype(cases)>>());
    }
}

} // namespace detail

} // namespace carven::evaluation::native
