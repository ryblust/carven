#pragma once

#include <carven/runtime/collection/slice.hpp>
#include <carven/runtime/collection/vector.hpp>
#include <carven/runtime/text/value.hpp>
#include <carven/runtime/value/tuple.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string_view>
#include <tuple>
#include <utility>

namespace carven::standard::fs {

struct QueryObservations final {
    runtime::Vector<runtime::String> files;
    runtime::Vector<runtime::String> directories;
    runtime::Vector<runtime::String> missing;
    // Metadata and symlink spellings used to reach the observed entries.
    runtime::Vector<runtime::String> paths;
    // False if a useful observation could not be represented or retained.
    bool complete = true;
};

class QueryObservationScope final {
public:
    explicit QueryObservationScope(QueryObservations& observations) noexcept;
    QueryObservationScope(const QueryObservationScope&) = delete;
    auto operator=(const QueryObservationScope&) -> QueryObservationScope& = delete;
    ~QueryObservationScope();

private:
    QueryObservations& observations;
    QueryObservations* previous;
    std::size_t previous_budget;
};

class TemporaryState;

struct Temporary final {
    std::shared_ptr<TemporaryState> state;
};

using TemporaryResult = runtime::Tuple<std::int32_t, Temporary>;
auto temporary(std::string_view parent) noexcept -> TemporaryResult;
auto temporary_path(const Temporary& directory) noexcept -> runtime::String;
auto cleanup(const Temporary& directory) noexcept -> std::int32_t;
auto keep(const Temporary& directory) noexcept -> void;

class ReaderState;

struct Reader final {
    std::shared_ptr<ReaderState> state;
};

struct OpenResult final {
    Reader reader;
    std::int32_t code;
    auto take_reader() noexcept -> Reader;
};

struct ReadResult final {
    runtime::Vector<std::uint8_t> bytes;
    std::int32_t code;
    auto take_bytes() noexcept -> runtime::Vector<std::uint8_t>;
};

struct StatusResult final {
    std::int32_t code;
    // 0: absent, 1: regular file, 2: directory, 3: another filesystem entry.
    std::int32_t kind;

    friend constexpr auto carven_fields(StatusResult*) noexcept {
        return std::tuple {
            std::pair {"code", &StatusResult::code},
            std::pair {"kind", &StatusResult::kind}
        };
    }
};

struct RemovalResult final {
    std::int32_t code;
    bool removed;

    friend constexpr auto carven_fields(RemovalResult*) noexcept {
        return std::tuple {
            std::pair {"code", &RemovalResult::code},
            std::pair {"removed", &RemovalResult::removed}
        };
    }
};

struct CopyResult final {
    std::int32_t code;
    bool copied;

    friend constexpr auto carven_fields(CopyResult*) noexcept {
        return std::tuple {
            std::pair {"code", &CopyResult::code},
            std::pair {"copied", &CopyResult::copied}
        };
    }
};

struct CreateResult final {
    std::int32_t code;
    bool created;

    friend constexpr auto carven_fields(CreateResult*) noexcept {
        return std::tuple {
            std::pair {"code", &CreateResult::code},
            std::pair {"created", &CreateResult::created}
        };
    }
};

struct PathResult final {
    std::int32_t code;
    runtime::String path;
    auto take_path() noexcept -> runtime::String;

    friend constexpr auto carven_fields(PathResult*) noexcept {
        return std::tuple {
            std::pair {"code", &PathResult::code},
            std::pair {"path", &PathResult::path}
        };
    }
};

struct PathsResult final {
    std::int32_t code;
    bool opaque = false;
    runtime::Vector<runtime::String> paths;
    auto take_paths() noexcept -> runtime::Vector<runtime::String>;

    friend constexpr auto carven_fields(PathsResult*) noexcept {
        return std::tuple {
            std::pair {"code", &PathsResult::code},
            std::pair {"opaque", &PathsResult::opaque},
            std::pair {"paths", &PathsResult::paths}
        };
    }
};

auto canonical(std::string_view path) noexcept -> PathResult;
auto single_link_path(std::string_view path) noexcept -> runtime::String;
auto resolve(std::string_view path) noexcept -> PathResult;

auto entries(std::string_view root) noexcept -> PathsResult;
auto link_status(std::string_view path) noexcept -> StatusResult;

auto files(std::string_view root, bool recursive, std::string_view excluded_root) noexcept
    -> PathsResult;
auto native_files(std::string_view root, bool recursive, std::string_view excluded_root) noexcept
    -> PathsResult;

auto open(std::string_view path) noexcept -> OpenResult;
auto open_regular(std::string_view path) noexcept -> OpenResult;
// The reader owns a noninheritable descriptor. Code -1 means the lock is busy.
auto lock_file(std::string_view path, bool exclusive, bool wait) noexcept -> OpenResult;
auto read(const Reader& reader, std::size_t limit) noexcept -> ReadResult;
// The maximum uint64 value denotes unavailable regular-file metadata.
auto size(const Reader& reader) noexcept -> std::uint64_t;
auto close(const Reader& reader) noexcept -> std::int32_t;

auto write_bytes(std::string_view path, runtime::Slice<std::uint8_t> bytes) noexcept
    -> std::int32_t;

auto write_atomic(std::string_view path, runtime::Slice<std::uint8_t> bytes) noexcept
    -> std::int32_t;
auto write_new(std::string_view path, runtime::Slice<std::uint8_t> bytes) noexcept -> CreateResult;

auto copy_file_if_different(std::string_view source, std::string_view destination) noexcept
    -> CopyResult;
auto rename_replace(std::string_view source, std::string_view destination) noexcept -> std::int32_t;
auto rename_new(std::string_view source, std::string_view destination) noexcept -> CreateResult;
auto read_link(std::string_view path) noexcept -> PathResult;
auto symlink_new(std::string_view target, std::string_view path) noexcept -> CreateResult;

auto status(std::string_view path) noexcept -> StatusResult;
// Opaque OS identity/change metadata; an absent entry has an empty signature.
auto signature(std::string_view path) noexcept -> PathResult;
auto content_revision(std::string_view path) noexcept -> runtime::String;
auto create_directory_new(std::string_view path) noexcept -> CreateResult;
auto create_directories(std::string_view path) noexcept -> std::int32_t;
auto remove(std::string_view path) noexcept -> RemovalResult;

} // namespace carven::standard::fs
