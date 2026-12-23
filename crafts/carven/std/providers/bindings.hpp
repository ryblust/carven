#pragma once

#include <carven/std/channel/native.hpp>
#include <carven/std/compiler/installation.hpp>
#include <carven/std/compiler/timing.hpp>
#include <carven/std/fs/native.hpp>
#include <carven/std/fs/path.hpp>
#include <carven/std/io/native.hpp>
#include <carven/std/process/native.hpp>
#include <carven/std/providers/ownership.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <string_view>

namespace carven::standard::detail {

// Project queries register only the capabilities explicitly marked for query use.
// Conversion arguments are ordered From, To. Empty names denote source-value conversions.
template<typename Operation, typename Conversion, typename Telemetry>
constexpr auto visit_bindings(
    Operation& operation, Conversion& conversion, bool query, Telemetry& telemetry
) noexcept -> void {
#define CARVEN_QUERY_OPERATION(symbol, effects)                                                    \
    operation.template operator()<&carven::standard::symbol>("carven::standard::" #symbol, effects)
#define CARVEN_STANDARD_OPERATION(symbol, effects)                                                 \
    if (!query) {                                                                                  \
        CARVEN_QUERY_OPERATION(symbol, effects);                                                   \
    }
    CARVEN_QUERY_OPERATION(channel::create, false);
    CARVEN_QUERY_OPERATION(channel::close, false);
    CARVEN_QUERY_OPERATION(channel::try_send, false);
    CARVEN_QUERY_OPERATION(channel::try_receive, false);
    CARVEN_QUERY_OPERATION(channel::send, false);
    CARVEN_QUERY_OPERATION(channel::receive, false);
    CARVEN_QUERY_OPERATION(channel::Result::available, false);
    CARVEN_QUERY_OPERATION(channel::Result::end, false);
    CARVEN_QUERY_OPERATION(channel::take_bytes, false);

    if (query) {
        operation.template operator()<&fs::open_regular, native::OperationWork<&fs::open>>(
            "carven::standard::fs::open",
            true
        );
    }
    CARVEN_STANDARD_OPERATION(fs::open, true);
    CARVEN_STANDARD_OPERATION(fs::lock_file, true);
    CARVEN_STANDARD_OPERATION(fs::temporary, true);
    CARVEN_STANDARD_OPERATION(fs::temporary_path, false);
    CARVEN_STANDARD_OPERATION(fs::cleanup, true);
    CARVEN_STANDARD_OPERATION(fs::keep, true);
    CARVEN_QUERY_OPERATION(fs::read, true);
    CARVEN_QUERY_OPERATION(fs::size, true);
    CARVEN_QUERY_OPERATION(fs::close, true);
    CARVEN_QUERY_OPERATION(fs::OpenResult::code, false);
    CARVEN_QUERY_OPERATION(fs::OpenResult::take_reader, false);
    CARVEN_STANDARD_OPERATION(fs::write_bytes, true);
    CARVEN_STANDARD_OPERATION(fs::write_atomic, true);
    CARVEN_STANDARD_OPERATION(fs::write_new, true);
    CARVEN_STANDARD_OPERATION(fs::copy_file_if_different, true);
    CARVEN_STANDARD_OPERATION(fs::rename_replace, true);
    CARVEN_STANDARD_OPERATION(fs::rename_new, true);
    CARVEN_QUERY_OPERATION(fs::read_link, true);
    CARVEN_STANDARD_OPERATION(fs::symlink_new, true);
    CARVEN_QUERY_OPERATION(fs::status, true);
    CARVEN_QUERY_OPERATION(fs::signature, true);
    CARVEN_STANDARD_OPERATION(fs::content_revision, true);
    CARVEN_STANDARD_OPERATION(fs::single_link_path, true);
    CARVEN_STANDARD_OPERATION(fs::create_directory_new, true);
    CARVEN_STANDARD_OPERATION(fs::create_directories, true);
    CARVEN_QUERY_OPERATION(fs::canonical, true);
    CARVEN_QUERY_OPERATION(fs::resolve, true);
    CARVEN_STANDARD_OPERATION(fs::remove, true);
    CARVEN_QUERY_OPERATION(fs::entries, true);
    CARVEN_QUERY_OPERATION(fs::link_status, true);
    CARVEN_QUERY_OPERATION(fs::files, true);
    CARVEN_STANDARD_OPERATION(fs::native_files, true);
    CARVEN_QUERY_OPERATION(fs::ReadResult::code, false);
    CARVEN_QUERY_OPERATION(fs::StatusResult::code, false);
    CARVEN_QUERY_OPERATION(fs::StatusResult::kind, false);
    CARVEN_STANDARD_OPERATION(fs::RemovalResult::code, false);
    CARVEN_STANDARD_OPERATION(fs::RemovalResult::removed, false);
    CARVEN_STANDARD_OPERATION(fs::CopyResult::code, false);
    CARVEN_STANDARD_OPERATION(fs::CopyResult::copied, false);
    CARVEN_STANDARD_OPERATION(fs::CreateResult::code, false);
    CARVEN_STANDARD_OPERATION(fs::CreateResult::created, false);
    CARVEN_QUERY_OPERATION(fs::PathResult::code, false);
    CARVEN_QUERY_OPERATION(fs::PathsResult::code, false);
    CARVEN_QUERY_OPERATION(fs::PathsResult::opaque, false);
    CARVEN_QUERY_OPERATION(fs::ReadResult::take_bytes, false);
    CARVEN_QUERY_OPERATION(fs::PathResult::take_path, false);
    CARVEN_QUERY_OPERATION(fs::PathsResult::take_paths, false);

    CARVEN_STANDARD_OPERATION(io::write_stdout, true);
    CARVEN_STANDARD_OPERATION(io::terminal_columns, true);
    CARVEN_STANDARD_OPERATION(io::stderr_is_terminal, true);
    CARVEN_STANDARD_OPERATION(io::stderr_supports_ansi, true);
    CARVEN_STANDARD_OPERATION(io::write_output, true);

    CARVEN_STANDARD_OPERATION(process::spawn, true);
    CARVEN_STANDARD_OPERATION(process::spawn_redirected, true);
    CARVEN_STANDARD_OPERATION(process::spawn_captured, true);
    CARVEN_STANDARD_OPERATION(process::parallelism, true);
    CARVEN_STANDARD_OPERATION(process::environment, true);
    CARVEN_STANDARD_OPERATION(process::environment_set, true);
    CARVEN_STANDARD_OPERATION(process::process_id, true);
    CARVEN_STANDARD_OPERATION(process::parent_process_id, true);
    CARVEN_STANDARD_OPERATION(process::arguments, true);
    CARVEN_STANDARD_OPERATION(process::executable, true);
    CARVEN_STANDARD_OPERATION(process::image_identity, true);
    CARVEN_STANDARD_OPERATION(process::find_executable, true);
    CARVEN_QUERY_OPERATION(process::operating_system, false);
    CARVEN_STANDARD_OPERATION(process::run_redirected, true);
    CARVEN_STANDARD_OPERATION(process::run_with_variable, true);
    CARVEN_STANDARD_OPERATION(process::group_new, false);
    CARVEN_STANDARD_OPERATION(process::group_spawn, true);
    CARVEN_STANDARD_OPERATION(process::group_spawn_to, true);
    CARVEN_STANDARD_OPERATION(process::group_spawn_with, true);
    CARVEN_STANDARD_OPERATION(process::group_wait_status, true);
    CARVEN_STANDARD_OPERATION(process::close_input, true);
    CARVEN_STANDARD_OPERATION(process::terminate, true);
    CARVEN_STANDARD_OPERATION(process::RunResult::status, false);
    CARVEN_STANDARD_OPERATION(process::RunResult::code, false);
    CARVEN_STANDARD_OPERATION(process::TextResult::code, false);
    CARVEN_STANDARD_OPERATION(process::ArgumentsResult::code, false);
    CARVEN_STANDARD_OPERATION(process::TextResult::take_text, false);
    CARVEN_STANDARD_OPERATION(process::ArgumentsResult::take_arguments, false);
    CARVEN_STANDARD_OPERATION(toolchain::detail::is_compiler, true);
    telemetry.template operator()<&toolchain::timing::begin_phase>(
        "carven::standard::toolchain::timing::begin_phase", true
    );
    telemetry.template operator()<&toolchain::timing::end_phase>(
        "carven::standard::toolchain::timing::end_phase", true
    );
#undef CARVEN_STANDARD_OPERATION
#undef CARVEN_QUERY_OPERATION

    // This module is an explicitly selected capability. Its declarations supply
    // identities and signatures; environment access and construction work remain policy.
    carven::providers::crafts::carven::std::fs::path::visit_native_bindings(
        [&]<auto Function>(std::string_view name) noexcept {
            operation.template operator()<Function, native::FreshResult>(name, false, true);
        }
    );

#define CARVEN_STANDARD_CONVERSION(type)                                                           \
    conversion.template operator()<carven::standard::type, carven::standard::type>(                \
        "carven::standard::" #type                                                                 \
    )
    CARVEN_STANDARD_CONVERSION(channel::Handle);
    CARVEN_STANDARD_CONVERSION(channel::Result);
    CARVEN_STANDARD_CONVERSION(fs::Reader);
    if (!query) {
        CARVEN_STANDARD_CONVERSION(fs::Temporary);
        CARVEN_STANDARD_CONVERSION(process::Handle);
        CARVEN_STANDARD_CONVERSION(process::Group);
    }
#undef CARVEN_STANDARD_CONVERSION

    conversion.template operator()<bool, bool>(std::string_view());
    conversion.template operator()<std::uint8_t, std::uint8_t>(std::string_view());
    conversion.template operator()<std::int32_t, std::int32_t>(std::string_view());
    conversion.template operator()<std::uint64_t, std::uint64_t>(std::string_view());
    conversion.template operator()<runtime::String, runtime::String>(std::string_view());
    conversion.template operator()<runtime::Vector<std::uint8_t>, runtime::Vector<std::uint8_t>>(
        std::string_view()
    );
    conversion
        .template operator()<runtime::Vector<runtime::String>, runtime::Vector<runtime::String>>(
            std::string_view()
        );
    conversion.template operator()<std::int32_t, std::size_t>(std::string_view());
    if constexpr (!std::same_as<std::uint64_t, std::size_t>) {
        conversion.template operator()<std::size_t, std::size_t>(std::string_view());
    }
}

} // namespace carven::standard::detail
