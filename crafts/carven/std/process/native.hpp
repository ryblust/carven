#pragma once

#include <carven/std/process/current.hpp>

#include <carven/runtime/collection/slice.hpp>
#include <carven/runtime/collection/vector.hpp>
#include <carven/runtime/execution/operation.hpp>
#include <carven/runtime/text/string.hpp>
#include <carven/runtime/value/tuple.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace carven::standard::process {

class State;

struct Handle final {
    std::shared_ptr<State> state;
};

using SpawnResult = runtime::Tuple<std::int32_t, Handle>;

auto spawn(
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view directory
) noexcept -> SpawnResult;

struct Exit final {
    std::int32_t index;
    std::int32_t status;
    std::int32_t code;
};

struct RunResult final {
    std::int32_t status;
    std::int32_t code;
};

auto spawn_redirected(
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view directory,
    std::string_view output,
    std::string_view error
) noexcept -> SpawnResult;

using CaptureResult = runtime::Tuple<std::int32_t, Handle, Handle>;
auto spawn_captured(
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view directory
) noexcept -> CaptureResult;

auto wait_any(std::span<const Handle> processes) noexcept -> Exit;

auto run_redirected(
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view directory,
    std::string_view output,
    std::string_view error
) noexcept -> RunResult;

auto run_with_variable(
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view name,
    std::string_view value
) noexcept -> RunResult;

struct Group final {
    std::shared_ptr<std::vector<Handle>> children;
};

auto group_new() noexcept -> Group;

auto group_spawn(
    const Group& group,
    std::string_view program,
    runtime::Slice<runtime::String> arguments
) noexcept -> std::int32_t;

auto group_spawn_to(
    const Group& group,
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view output
) noexcept -> std::int32_t;

auto group_spawn_with(
    const Group& group,
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view directory,
    std::string_view output,
    std::string_view error,
    runtime::Slice<runtime::String> variables
) noexcept -> std::int32_t;

using GroupResult = runtime::Tuple<std::int32_t, std::int32_t, std::int32_t>;

auto group_wait_status(const Group& group) noexcept -> GroupResult;

using ReadResult = runtime::Tuple<std::int32_t, bool, runtime::Vector<std::uint8_t>>;

auto read(Handle process, std::size_t limit) noexcept
    -> runtime::execution::AsyncOperation<ReadResult>;

auto write(Handle process, runtime::Vector<std::uint8_t> bytes) noexcept
    -> runtime::execution::AsyncOperation<std::int32_t>;

using WaitResult = runtime::Tuple<std::int32_t, std::int32_t>;

auto wait(Handle process) noexcept -> runtime::execution::AsyncOperation<WaitResult>;
auto close_input(const Handle& process) noexcept -> std::int32_t;
auto terminate(const Handle& process) noexcept -> std::int32_t;

} // namespace carven::standard::process
