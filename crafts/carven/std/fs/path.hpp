// Generated from the module's import(cpp) declarations. Do not edit.
#pragma once
#include <carven/runtime/hosting/service.hpp>
#include <carven/runtime/text/value.hpp>
#include <carven/runtime/value/outcome.hpp>
#include <carven/runtime/value/void.hpp>
#include <array>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <tuple>

namespace carven::providers::crafts::carven::std::fs::path::parent {

using Result = ::carven::runtime::String;
using Completion = ::carven::runtime::Outcome<::carven::runtime::String>;
using Parameters = ::std::tuple<::std::string_view>;
using Arguments = ::std::tuple<const ::std::string_view>;
using Failures = ::std::tuple<>;
template<::std::size_t I> using Parameter = ::std::tuple_element_t<I, Parameters>;
template<::std::size_t I> using Argument = ::std::tuple_element_t<I, Arguments>;
inline constexpr ::std::string_view source_module = "crafts.carven.std.fs.path";
inline constexpr ::std::string_view source_name = "parent";
inline constexpr ::std::array<::carven::runtime::hosting::ParameterAccess, 1> parameter_accesses{::carven::runtime::hosting::ParameterAccess::Read};
inline constexpr auto service = ::carven::runtime::hosting::make_service<"crafts.carven.std.fs.path.parent", Result, Arguments, Failures, false>(parameter_accesses, ::std::tuple<>{}, "");
inline constexpr ::std::string_view binding_name = "carven::standard::fs::parent";
using Function = Result (*)(Argument<0>) noexcept;

}
namespace carven::standard::fs {

auto (parent)(::carven::providers::crafts::carven::std::fs::path::parent::Argument<0>) noexcept -> ::carven::providers::crafts::carven::std::fs::path::parent::Result;

}

namespace carven::providers::crafts::carven::std::fs::path::join {

using Result = ::carven::runtime::String;
using Completion = ::carven::runtime::Outcome<::carven::runtime::String>;
using Parameters = ::std::tuple<::std::string_view, ::std::string_view>;
using Arguments = ::std::tuple<const ::std::string_view, const ::std::string_view>;
using Failures = ::std::tuple<>;
template<::std::size_t I> using Parameter = ::std::tuple_element_t<I, Parameters>;
template<::std::size_t I> using Argument = ::std::tuple_element_t<I, Arguments>;
inline constexpr ::std::string_view source_module = "crafts.carven.std.fs.path";
inline constexpr ::std::string_view source_name = "join";
inline constexpr ::std::array<::carven::runtime::hosting::ParameterAccess, 2> parameter_accesses{::carven::runtime::hosting::ParameterAccess::Read, ::carven::runtime::hosting::ParameterAccess::Read};
inline constexpr auto service = ::carven::runtime::hosting::make_service<"crafts.carven.std.fs.path.join", Result, Arguments, Failures, false>(parameter_accesses, ::std::tuple<>{}, "");
inline constexpr ::std::string_view binding_name = "carven::standard::fs::join";
using Function = Result (*)(Argument<0>, Argument<1>) noexcept;

}
namespace carven::standard::fs {

auto (join)(::carven::providers::crafts::carven::std::fs::path::join::Argument<0>, ::carven::providers::crafts::carven::std::fs::path::join::Argument<1>) noexcept -> ::carven::providers::crafts::carven::std::fs::path::join::Result;

}

namespace carven::providers::crafts::carven::std::fs::path::filename {

using Result = ::carven::runtime::String;
using Completion = ::carven::runtime::Outcome<::carven::runtime::String>;
using Parameters = ::std::tuple<::std::string_view>;
using Arguments = ::std::tuple<const ::std::string_view>;
using Failures = ::std::tuple<>;
template<::std::size_t I> using Parameter = ::std::tuple_element_t<I, Parameters>;
template<::std::size_t I> using Argument = ::std::tuple_element_t<I, Arguments>;
inline constexpr ::std::string_view source_module = "crafts.carven.std.fs.path";
inline constexpr ::std::string_view source_name = "filename";
inline constexpr ::std::array<::carven::runtime::hosting::ParameterAccess, 1> parameter_accesses{::carven::runtime::hosting::ParameterAccess::Read};
inline constexpr auto service = ::carven::runtime::hosting::make_service<"crafts.carven.std.fs.path.filename", Result, Arguments, Failures, false>(parameter_accesses, ::std::tuple<>{}, "");
inline constexpr ::std::string_view binding_name = "carven::standard::fs::filename";
using Function = Result (*)(Argument<0>) noexcept;

}
namespace carven::standard::fs {

auto (filename)(::carven::providers::crafts::carven::std::fs::path::filename::Argument<0>) noexcept -> ::carven::providers::crafts::carven::std::fs::path::filename::Result;

}

namespace carven::providers::crafts::carven::std::fs::path {

template<typename Visitor> constexpr auto visit_native_bindings(Visitor visitor) noexcept -> void {
    visitor.template operator()<static_cast<::carven::providers::crafts::carven::std::fs::path::parent::Function>(&::carven::standard::fs::parent)>(::carven::providers::crafts::carven::std::fs::path::parent::binding_name);
    visitor.template operator()<static_cast<::carven::providers::crafts::carven::std::fs::path::join::Function>(&::carven::standard::fs::join)>(::carven::providers::crafts::carven::std::fs::path::join::binding_name);
    visitor.template operator()<static_cast<::carven::providers::crafts::carven::std::fs::path::filename::Function>(&::carven::standard::fs::filename)>(::carven::providers::crafts::carven::std::fs::path::filename::binding_name);
}

}
