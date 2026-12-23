#include "build.hpp"

#include "binding.hpp"

#include <carven/api/crafts/carven/std/build/actions.hpp>
#include <carven/api/driver/project.hpp>

#include <utility>

namespace carven::evaluation::native {

namespace project_api = ::carven::api::driver::project;
namespace actions = ::carven::api::crafts::carven::std::build::actions;

template<auto... Functions>
struct Operations {
    static auto contains(std::string_view name) noexcept -> bool {
        return ((name == ::carven::contract<Functions>::binding_name) || ...);
    }

    static auto add(CatalogBuilder& builder) noexcept -> void {
        (builder.generated<Functions, ::carven::standard::native::FreshResult>(), ...);
    }
};

using Queries = Operations<&actions::describe_project>;
using Actions = Operations<&project_api::project, &actions::build_selected,
                           &actions::test_selected, &actions::run_selected>;
static constexpr std::string_view request = "carven::evaluation::native::project_command";

auto host_binding(std::string_view name) noexcept -> bool {
    return name == request || Actions::contains(name) || Queries::contains(name);
}

template<typename Command>
auto build_catalog(const Command& command, bool query) noexcept -> Catalog {
    auto builder = CatalogBuilder();
    const auto mode = query ? CatalogMode::ProjectQuery : CatalogMode::Standard;
    standard_bindings(builder, mode);
    builder.value(request, carrier_type<Command>(), Object::own(command));
    if (query) {
        Queries::add(builder);
    } else {
        Actions::add(builder);
    }
    return std::move(builder).finish(mode);
}

using DriverCommand = ::carven::contract<&project_api::project>::Parameter<1>;
template auto build_catalog<DriverCommand>(const DriverCommand&, bool) noexcept -> Catalog;

} // namespace carven::evaluation::native
