#include <carven/providers/tests/fixtures/codegen/interop/bridge.hpp>
#include <carven/api/tests/fixtures/codegen/interop/bridge.hpp>

#include <tuple>
#include <type_traits>

namespace api = carven::api::tests::fixtures::codegen::interop;
namespace providers = carven::providers::tests::fixtures::codegen::interop;
using Transfer = carven::contract<&api::bridge::transfer>;

static_assert(std::tuple_size_v<Transfer::Failures> == 2);
static_assert(std::is_same_v<Transfer::Parameter<0>, providers::bridge::read::Parameter<0>>);
static_assert(std::is_same_v<Transfer::Argument<0>, providers::bridge::read::Argument<0>>);
static_assert(std::is_same_v<Transfer::Result, providers::bridge::read::Result>);
static_assert(std::is_same_v<Transfer::Completion, decltype(api::bridge::transfer(0))>);
