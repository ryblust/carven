#include <carven/api/tests/fixtures/codegen/interop/bridge.hpp>
#include <carven/providers/tests/fixtures/codegen/interop/bridge.hpp>

#include <type_traits>

namespace api = carven::api::tests::fixtures::codegen::interop;
namespace providers = carven::providers::tests::fixtures::codegen::interop;

static_assert(std::is_same_v<api::input::Error, providers::input::Error>);
static_assert(!std::is_same_v<api::input::Error, api::output::Error>);
