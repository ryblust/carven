#include <carven/std/fs/native.hpp>
#include <carven/std/fs/path.hpp>

#include <carven/runtime/text/utf8.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <string>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#if defined(__APPLE__)
#include <sys/attr.h>
#include <sys/param.h>
#include <sys/vnode.h>
#include <uuid/uuid.h>
#endif

#if defined(__linux__)
#include <linux/fs.h>
#include <sys/syscall.h>
#endif

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace carven::standard::fs {

namespace path_contract = ::carven::providers::crafts::carven::std::fs::path;

class ReaderState final {
public:
    std::unique_ptr<std::FILE, decltype(&std::fclose)> file;
    std::filesystem::path observed_path;
    std::filesystem::path physical_path;

    explicit ReaderState(std::FILE* stream) noexcept : file(stream, &std::fclose) {}
};

namespace {

thread_local QueryObservations* active_query = nullptr;
thread_local std::size_t observation_budget = 0;

using ObservationPaths = runtime::Vector<runtime::String>;

auto record_path(ObservationPaths& paths, const std::filesystem::path& path) noexcept -> void {
    if (observation_budget == 0) {
        return;
    }
    const auto encoded = path.generic_u8string();
    const auto value =
        std::string_view(reinterpret_cast<const char*>(encoded.data()), encoded.size());
    if (!runtime::utf8_is_valid(value)) {
        active_query->complete = false;
        return;
    }
    if (!paths.empty() && (paths.end() - 1)->as_str() == value) {
        return;
    }
    // Keep space for other query data in the JSON response. Charge up to six
    // bytes for escaped control characters, plus JSON punctuation.
    auto bytes = value.size() + 3;
    for (const auto character : value) {
        const auto byte = static_cast<unsigned char>(character);
        bytes += byte < 0x20 ? 5 : byte == '"' || byte == '\\' ? 1 : 0;
    }
    if (bytes >= observation_budget) {
        observation_budget = 0;
        active_query->complete = false;
        return;
    }
    observation_budget -= bytes;
    paths.push(runtime::String::from_str(value));
}

auto deduplicate(ObservationPaths& paths) noexcept -> void {
    if (paths.size() < 2) {
        return;
    }
    std::ranges::sort(paths, {}, [](const auto& path) noexcept { return path.as_str(); });
    auto unique = ObservationPaths();
    auto last = std::string_view();
    for (auto& path : paths) {
        if (unique.empty() || last != path.as_str()) {
            unique.push(std::move(path));
            last = (unique.end() - 1)->as_str();
        }
    }
    paths = std::move(unique);
}

auto absent(const std::error_code& error) noexcept -> bool {
    return error == std::errc::no_such_file_or_directory || error == std::errc::not_a_directory;
}

// Keep lexical spellings across symlink/.. boundaries. Looking at a normalized
// spelling can otherwise name a different entry than the one the provider used.
auto observe_aliases(const std::filesystem::path& absolute) noexcept -> void {
    auto prefix = absolute.root_path();
    for (const auto& component : absolute.relative_path()) {
        if (observation_budget == 0) {
            return;
        }
        prefix /= component;
        auto error = std::error_code();
        const auto link = std::filesystem::symlink_status(prefix, error);
        if (error) {
            if (!absent(error)) {
                active_query->complete = false;
            }
            return;
        }
        if (std::filesystem::is_symlink(link)) {
            record_path(active_query->paths, prefix);
            const auto target = std::filesystem::read_symlink(prefix, error);
            if (error) {
                active_query->complete = false;
                return;
            }
            record_path(active_query->paths, prefix.parent_path() / target);
        }
    }
}

auto observation_path(const std::filesystem::path& path) noexcept -> std::filesystem::path {
    auto error = std::error_code();
    auto absolute = std::filesystem::absolute(path, error);
    if (error) {
        active_query->complete = false;
        return {};
    }
    return absolute;
}

auto observe_resolution(
    const std::filesystem::path& input, const std::filesystem::path& resolved
) noexcept -> void {
    observe_aliases(input);
    if (resolved != input.lexically_normal()) {
        record_path(active_query->paths, input);
        record_path(active_query->paths, resolved);
    }
}

auto observe_access(
    const std::filesystem::path& path,
    ObservationPaths QueryObservations::* category,
    bool follow = true,
    std::filesystem::path* physical_path = nullptr
) noexcept -> std::filesystem::path {
    if (active_query == nullptr || observation_budget == 0) {
        return {};
    }
    auto absolute = observation_path(path);
    if (absolute.empty()) {
        return {};
    }
    record_path(active_query->*category, absolute);
    if (category == &QueryObservations::missing) {
        observe_aliases(absolute);
        auto error = std::error_code();
        const auto physical = std::filesystem::weakly_canonical(absolute, error);
        if (error) {
            active_query->complete = false;
        } else if (physical != absolute) {
            const auto status = std::filesystem::status(physical, error);
            if (absent(error) || (!error && !std::filesystem::exists(status))) {
                record_path(active_query->missing, physical);
            }
        }
        return absolute;
    }
    if (!follow) {
        observe_aliases(absolute);
        return absolute;
    }
    auto error = std::error_code();
    const auto physical = std::filesystem::canonical(absolute, error);
    if (error) {
        active_query->complete = false;
        observe_aliases(absolute);
    } else if (physical != absolute) {
        observe_resolution(absolute, physical);
        if (category != &QueryObservations::paths) {
            record_path(active_query->*category, physical);
        }
        if (physical_path != nullptr) {
            *physical_path = physical;
        }
    }
    return absolute;
}

auto observe_status(
    const std::filesystem::path& path,
    const std::error_code& error,
    bool missing = false,
    bool follow = true
) noexcept -> void {
    if (active_query == nullptr) {
        return;
    }
    if (missing || absent(error)) {
        observe_access(path, &QueryObservations::missing);
    } else {
        if (error) {
            active_query->complete = false;
        }
        observe_access(path, &QueryObservations::paths, follow && !error);
    }
}

auto observe_open_failure(const std::filesystem::path& path, int code) noexcept -> void {
    observe_status(path, std::error_code(code, std::generic_category()));
}

auto make_reader(std::FILE* file, const std::filesystem::path& path) noexcept -> Reader {
    auto state = std::make_shared<ReaderState>(file);
    if (active_query != nullptr) {
        state->observed_path =
            observe_access(path, &QueryObservations::paths, true, &state->physical_path);
    }
    return {.state = std::move(state)};
}

auto path_from_utf8(std::string_view value) noexcept -> std::filesystem::path {
    return std::filesystem::path(std::u8string(value.begin(), value.end()));
}

auto path_text(const std::filesystem::path& path) noexcept -> runtime::String {
    const auto encoded = path.generic_u8string();
    return runtime::String::from_str(
        std::string_view(reinterpret_cast<const char*>(encoded.data()), encoded.size())
    );
}

auto io_error() noexcept -> std::int32_t {
    return errno == 0 ? EIO : errno;
}

#if defined(__APPLE__)
template <typename Attributes>
auto full_spelling(const Attributes& entry) noexcept -> std::string_view {
    constexpr auto offset = offsetof(Attributes, spelling);
    const auto length = entry.name.attr_length;
    if (entry.name.attr_dataoffset != offset - offsetof(Attributes, name) || length < 2
        || length > sizeof(entry.spelling) || entry.length < offset + length
        || entry.spelling[length - 1] != '\0') {
        return {};
    }
    return std::string_view(entry.spelling, length - 1);
}
#endif

#if defined(__APPLE__)
auto regular_file_path(const std::filesystem::path& path) noexcept -> std::filesystem::path {
    if (!path.is_absolute()) {
        return {};
    }
    // Darwin packs fixed attributes in bit order before the path bytes.
#pragma pack(push, 4)
    struct {
        std::uint32_t length;
        attribute_set_t returned;
        fsobj_type_t kind;
        attrreference_t name;
        std::uint32_t links;
        char spelling[MAXPATHLEN];
    } entry {};
#pragma pack(pop)
    auto attributes = attrlist {};
    attributes.bitmapcount = ATTR_BIT_MAP_COUNT;
    attributes.commonattr = ATTR_CMN_RETURNED_ATTRS | ATTR_CMN_OBJTYPE | ATTR_CMN_FULLPATH;
    attributes.fileattr = ATTR_FILE_LINKCOUNT;
    // FULLPATH resolves symlinks in every component. A multiply linked file
    // can report another directory entry, so let the general resolver handle it.
    if (::getattrlist(
            path.c_str(), &attributes, &entry, sizeof(entry), FSOPT_PACK_INVAL_ATTRS
        ) != 0 || entry.returned.commonattr != attributes.commonattr
        || entry.returned.fileattr != attributes.fileattr || entry.kind != VREG || entry.links != 1) {
        return {};
    }
    const auto spelling = full_spelling(entry);
    if (spelling.empty() || spelling.front() != '/' || spelling.find('\0') != spelling.npos) {
        return {};
    }
    return std::filesystem::path(spelling);
}
#elif defined(__linux__)
auto regular_file_path(const std::filesystem::path& path) noexcept -> std::filesystem::path {
    if (!path.is_absolute()) {
        return {};
    }
    auto error = std::error_code();
    auto resolved = std::filesystem::canonical(path, error);
    struct stat info {};
    if (error || ::stat(resolved.c_str(), &info) != 0 || !S_ISREG(info.st_mode)
        || info.st_nlink != 1) {
        return {};
    }
    return resolved;
}
#endif

auto canonical_path(const std::filesystem::path& path, std::error_code& error) noexcept
    -> std::filesystem::path {
#if defined(__APPLE__)
    auto resolved = regular_file_path(path);
    if (!resolved.empty()) {
        error.clear();
        return resolved;
    }
#endif
    return std::filesystem::canonical(path, error);
}

auto resolve_path(std::string_view path, bool require_existing) noexcept -> PathResult {
    if (path.find('\0') != std::string_view::npos) {
        return {.code = EINVAL, .path = {}};
    }
    auto error = std::error_code();
    auto input = path_from_utf8(path);
    if (!input.is_absolute()) {
        input = std::filesystem::absolute(input, error);
    }
    if (error) {
        if (active_query != nullptr) {
            active_query->complete = false;
        }
        return {.code = error.value(), .path = {}};
    }
    const auto resolved = require_existing ? canonical_path(input, error)
                                           : std::filesystem::weakly_canonical(input, error);
    if (error) {
        if (require_existing) {
            observe_status(input, error);
        } else if (active_query != nullptr) {
            active_query->complete = false;
            observe_aliases(input);
        }
        return {.code = error.value(), .path = {}};
    }
    if (active_query != nullptr) {
        if (require_existing) {
            record_path(active_query->paths, input);
            observe_resolution(input, resolved);
        } else {
            observe_aliases(input);
        }
    }
    const auto encoded = resolved.generic_u8string();
    const auto value =
        std::string_view(reinterpret_cast<const char*>(encoded.data()), encoded.size());
    if (!runtime::utf8_is_valid(value)) {
        return {.code = EILSEQ, .path = {}};
    }
    return {.code = 0, .path = runtime::String::from_str(value)};
}

} // namespace

QueryObservationScope::QueryObservationScope(QueryObservations& observations) noexcept
    : observations(observations), previous(std::exchange(active_query, &observations)),
      previous_budget(std::exchange(observation_budget, 4 * 1024 * 1024)) {}

QueryObservationScope::~QueryObservationScope() {
    active_query = previous;
    observation_budget = previous_budget;
    deduplicate(observations.files);
    deduplicate(observations.directories);
    deduplicate(observations.missing);
    deduplicate(observations.paths);
}

// Copies refer to one reservation. Never remove a different directory at the same path.
class TemporaryState final {
public:
    std::filesystem::path path;
    bool owned = false;
#if defined(_WIN32)
    HANDLE directory = INVALID_HANDLE_VALUE;
#elif !defined(__wasi__)
    int directory = -1;
#endif

    auto release() noexcept -> void {
        owned = false;
#if defined(_WIN32)
        if (directory != INVALID_HANDLE_VALUE) {
            CloseHandle(std::exchange(directory, INVALID_HANDLE_VALUE));
        }
#elif !defined(__wasi__)
        if (directory >= 0) {
            ::close(std::exchange(directory, -1));
        }
#endif
    }

    auto clean() noexcept -> std::int32_t {
        if (!owned) {
            return 0;
        }
#if defined(_WIN32)
        // Keep the original directory pinned against rename until cleanup.
        release();
#elif !defined(__wasi__)
        struct stat original {};
        struct stat current {};
        if (::fstat(directory, &original) != 0 || ::lstat(path.c_str(), &current) != 0) {
            return io_error();
        }
        if (original.st_dev != current.st_dev || original.st_ino != current.st_ino) {
            return EINVAL;
        }
#endif
        auto error = std::error_code();
        std::filesystem::remove_all(path, error);
        if (!error) {
            release();
        }
        return error.value();
    }

    ~TemporaryState() noexcept {
        clean();
        release();
    }
};

auto temporary(std::string_view parent) noexcept -> TemporaryResult {
    const auto failure = [](std::int32_t code) noexcept -> TemporaryResult {
        return {code, {{}, {}}};
    };
#if defined(__wasi__)
    (void)parent;
    return failure(ENOTSUP);
#else
    if (parent.find('\0') != std::string_view::npos || !runtime::utf8_is_valid(parent)) {
        return failure(EINVAL);
    }
    auto error = std::error_code();
    const auto base =
        parent.empty() ? std::filesystem::temp_directory_path(error) : path_from_utf8(parent);
    if (error) {
        return failure(error.value());
    }
    const auto root = std::filesystem::canonical(base, error);
    if (error) {
        return failure(error.value());
    }
    auto state = std::make_shared<TemporaryState>();
#if defined(_WIN32)
    static auto serial = std::atomic<std::uint64_t> {0};
    for (auto i = 0; i < 128; ++i) {
        state->path = root
            / ("carven-" + std::to_string(GetCurrentProcessId()) + "-"
               + std::to_string(serial.fetch_add(1, std::memory_order_relaxed)));
        if (CreateDirectoryW(state->path.c_str(), nullptr)) {
            state->directory = CreateFileW(
                state->path.c_str(),
                FILE_READ_ATTRIBUTES,
                FILE_SHARE_READ | FILE_SHARE_WRITE,
                nullptr,
                OPEN_EXISTING,
                FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
                nullptr
            );
            if (state->directory == INVALID_HANDLE_VALUE) {
                const auto code = GetLastError();
                RemoveDirectoryW(state->path.c_str());
                return failure(static_cast<std::int32_t>(code));
            }
            break;
        }
        const auto code = GetLastError();
        if (code != ERROR_ALREADY_EXISTS) {
            return failure(static_cast<std::int32_t>(code));
        }
    }
    if (state->directory == INVALID_HANDLE_VALUE) {
        return failure(EEXIST);
    }
#else
    auto pattern = (root / "carven-XXXXXX").string();
    if (!runtime::utf8_is_valid(pattern)) {
        return failure(EILSEQ);
    }
    if (!::mkdtemp(pattern.data())) {
        return failure(io_error());
    }
    state->path = pattern;
    state->directory = ::open(pattern.c_str(), O_DIRECTORY | O_NOFOLLOW | O_RDONLY | O_CLOEXEC);
    if (state->directory < 0) {
        const auto code = io_error();
        ::rmdir(pattern.c_str());
        return failure(code);
    }
#endif
    state->owned = true;
    return {0, {Temporary {std::move(state)}, {}}};
#endif
}

auto temporary_path(const Temporary& directory) noexcept -> runtime::String {
    return path_text(directory.state->path);
}

auto cleanup(const Temporary& directory) noexcept -> std::int32_t {
    return directory.state->clean();
}

auto keep(const Temporary& directory) noexcept -> void {
    directory.state->release();
}

auto OpenResult::take_reader() noexcept -> Reader {
    return std::move(reader);
}

auto ReadResult::take_bytes() noexcept -> runtime::Vector<std::uint8_t> {
    return std::move(bytes);
}

auto PathResult::take_path() noexcept -> runtime::String {
    return std::move(path);
}

auto PathsResult::take_paths() noexcept -> runtime::Vector<runtime::String> {
    return std::move(paths);
}

auto canonical(std::string_view path) noexcept -> PathResult {
    return resolve_path(path, true);
}

auto single_link_path(std::string_view path) noexcept -> runtime::String {
#if defined(__APPLE__) || defined(__linux__)
    if (path.find('\0') == std::string_view::npos) {
        const auto name = regular_file_path(path_from_utf8(path)).native();
        if (runtime::utf8_is_valid(name)) {
            return runtime::String::from_str(name);
        }
    }
#else
    (void)path;
#endif
    return {};
}

auto resolve(std::string_view path) noexcept -> PathResult {
    return resolve_path(path, false);
}

auto filename(path_contract::filename::Argument<0> path) noexcept
    -> path_contract::filename::Result {
    return path_text(path_from_utf8(path).filename());
}

auto parent(path_contract::parent::Argument<0> path) noexcept -> path_contract::parent::Result {
    return path_text(path_from_utf8(path).parent_path());
}

auto join(path_contract::join::Argument<0> base, path_contract::join::Argument<1> path) noexcept
    -> path_contract::join::Result {
    return path_text(path_from_utf8(base) / path_from_utf8(path));
}

auto remove(std::string_view path) noexcept -> RemovalResult {
    if (path.find('\0') != std::string_view::npos) {
        return {.code = EINVAL, .removed = false};
    }
    auto error = std::error_code();
    const auto removed = std::filesystem::remove(path_from_utf8(path), error);
    return {.code = error.value(), .removed = removed};
}

namespace {

constexpr auto native_search_paths = "carven-native-search-v1";
constexpr auto native_search_directory_aliases = "carven-native-search-v2";

struct DirectoryAliases {
    std::filesystem::path root;
    std::unordered_set<std::filesystem::path> directories;
    std::unordered_map<std::filesystem::path, std::filesystem::path> links;
};

auto within(const std::filesystem::path& path, const std::filesystem::path& root) noexcept -> bool {
    return std::mismatch(root.begin(), root.end(), path.begin(), path.end()).first == root.end();
}

auto opaque_scan() noexcept -> PathsResult {
    if (active_query != nullptr) {
        active_query->complete = false;
    }
    return {.code = 0, .opaque = true, .paths = {}};
}

// Resolve against the directories actually scanned. Checking just the final
// canonical path would allow a link to pass through an unobserved tree.
auto resolve_directory(
    std::filesystem::path& current,
    const std::filesystem::path& target,
    const DirectoryAliases& observed,
    std::size_t& remaining
) noexcept -> bool {
    auto part = target.begin();
    if (target.has_root_path()) {
        if (!target.is_absolute()) {
            return false;
        }
        const auto [prefix, suffix] =
            std::mismatch(observed.root.begin(), observed.root.end(), part, target.end());
        if (prefix != observed.root.end()) {
            return false;
        }
        part = suffix;
        current = observed.root;
    }
    for (; part != target.end(); ++part) {
        if (part->empty() || *part == ".") {
            continue;
        }
        if (*part == "..") {
            if (current == observed.root) {
                return false;
            }
            current = current.parent_path();
            continue;
        }
        current /= *part;
        if (observed.directories.contains(current)) {
            continue;
        }
        const auto link = observed.links.find(current);
        if (link == observed.links.end() || remaining == 0) {
            return false;
        }
        --remaining;
        current = current.parent_path();
        if (!resolve_directory(current, link->second, observed, remaining)) {
            return false;
        }
    }
    return true;
}

auto record_directory_aliases(
    const DirectoryAliases& observed,
    const std::filesystem::path& excluded,
    ObservationPaths& paths
) noexcept -> bool {
    for (const auto& [path, spelling] : observed.links) {
        auto resolved = path.parent_path();
        auto remaining = std::size_t {40};
        auto error = std::error_code();
        // Do not expose the unscanned output tree under another spelling.
        if (!resolve_directory(resolved, spelling, observed, remaining)
            || (!excluded.empty() && within(excluded, resolved))
            || std::filesystem::canonical(path, error) != resolved || error
            || std::filesystem::read_symlink(path, error).native() != spelling.native() || error) {
            return false;
        }
        if (active_query != nullptr) {
            observe_resolution(path, resolved);
            record_path(active_query->directories, resolved);
        }
        // Filesystem paths cannot start with NUL. Frame each field so path
        // bytes, including delimiters and repeated separators, stay distinct.
        auto key = std::string(1, '\0');
        for (const auto& field : {path.u8string(), spelling.u8string(), resolved.u8string()}) {
            key.append(std::to_string(field.size()));
            key.push_back(':');
            key.append(reinterpret_cast<const char*>(field.data()), field.size());
        }
        if (!runtime::utf8_is_valid(key)) {
            return false;
        }
        paths.push(runtime::String::from_str(key));
    }
    return true;
}

#if defined(_WIN32)
// Some directory reparse points are not exposed as symlinks by the library.
// Do not recurse through a redirect we cannot interpret.
auto unknown_directory_redirect(const std::filesystem::path& path) noexcept -> bool {
    const auto flags = ::GetFileAttributesW(path.c_str());
    return flags == INVALID_FILE_ATTRIBUTES || (flags & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
}
#endif

auto scan_files(
    std::string_view root,
    bool recursive,
    std::string_view excluded_root,
    bool native_search
) noexcept -> PathsResult {
    if (root.find('\0') != std::string_view::npos
        || excluded_root.find('\0') != std::string_view::npos) {
        return {.code = EINVAL, .paths = {}};
    }
    auto error = std::error_code();
    const auto path = path_from_utf8(root);
    auto root_link = false;
    if (native_search) {
        const auto status = std::filesystem::symlink_status(path, error);
        if (status.type() == std::filesystem::file_type::not_found) {
            observe_status(path, error, true, false);
            return {.code = 0, .paths = {}};
        }
        if (error) {
            observe_status(path, error, false, false);
            return {.code = 0, .opaque = true, .paths = {}};
        }
        root_link = std::filesystem::is_symlink(status);
    }
    if (!std::filesystem::exists(path, error)) {
        observe_status(path, error, !error);
        if (root_link) {
            return {.code = 0, .opaque = true, .paths = {}};
        }
        return {.code = error.value(), .paths = {}};
    }
    auto excluded = std::filesystem::path();
    if (!excluded_root.empty()) {
        const auto excluded_path = path_from_utf8(excluded_root);
        excluded = std::filesystem::weakly_canonical(excluded_path, error);
        if (active_query != nullptr) {
            const auto absolute = observation_path(excluded_path);
            if (!absolute.empty()) {
                observe_aliases(absolute);
            }
        }
        if (error) {
            if (active_query != nullptr) {
                active_query->complete = false;
            }
            return {.code = error.value(), .paths = {}};
        }
    }
    const auto is_excluded = [&](const std::filesystem::path& candidate) noexcept {
        if (excluded.empty()) {
            return false;
        }
        const auto identity = native_search ? canonical_path(candidate, error)
                                            : std::filesystem::canonical(candidate, error);
        if (active_query != nullptr && !error) {
            const auto spelling = observation_path(candidate);
            if (!spelling.empty() && identity != spelling) {
                observe_resolution(spelling, identity);
            }
        }
        return !error && within(identity, excluded);
    };
    if (is_excluded(path)) {
        observe_status(path, error);
        if (native_search) {
            const auto spelling = std::filesystem::absolute(path, error).lexically_normal();
            if (error || root_link || !within(spelling, excluded)) {
                return {.code = 0, .opaque = true, .paths = {}};
            }
        }
        return {.code = 0, .paths = {}};
    }
    if (error) {
        observe_status(path, error);
        if (root_link) {
            return {.code = 0, .opaque = true, .paths = {}};
        }
        return {.code = error.value(), .paths = {}};
    }
    auto aliases = DirectoryAliases {};
    if (native_search && recursive) {
        aliases.root = std::filesystem::canonical(path, error);
        if (error) {
            return opaque_scan();
        }
#if defined(_WIN32)
        if (unknown_directory_redirect(aliases.root)) {
            return opaque_scan();
        }
#endif
        aliases.directories.insert(aliases.root);
    }
    // The iterator never follows child symlinks. From a physical root, ordinary
    // entries are physical too, and pruning the excluded directory cuts its tree.
#if defined(_WIN32)
    constexpr auto physical_entries = false;
#else
    const auto physical_entries = native_search && recursive && active_query == nullptr
        && aliases.root.native() == path.native();
#endif
    auto iterator = std::filesystem::recursive_directory_iterator(path, error);
    if (error) {
        observe_status(path, error);
    } else {
        observe_access(path, &QueryObservations::directories);
    }
    auto paths = runtime::Vector<runtime::String>();
    while (!error && iterator != std::filesystem::recursive_directory_iterator()) {
        if (!recursive) {
            iterator.disable_recursion_pending();
        }
        const auto link = native_search && iterator->is_symlink(error);
        if (error) {
            observe_status(iterator->path(), error);
            return {.code = 0, .opaque = true, .paths = {}};
        }
        auto entering = std::filesystem::path();
        if (active_query != nullptr && observation_budget != 0) {
            auto observation_error = std::error_code();
            const auto entry = iterator->symlink_status(observation_error);
            if (observation_error) {
                observe_status(iterator->path(), observation_error);
            } else if (std::filesystem::is_symlink(entry)) {
                // files() follows symlinks to classify regular-file results,
                // while the recursive iterator never enters symlink children.
                observe_status(iterator->path(), {}, false, false);
            } else if (std::filesystem::is_directory(entry)) {
                entering = iterator->path();
            }
        }
        // A lookup such as <gate/../header> can start succeeding when an empty
        // directory appears. Record it without changing ordinary files() scans.
        const auto excluded_entry = physical_entries && !link
            ? iterator->path().native() == excluded.native()
            : is_excluded(iterator->path());
        if (link && error) {
            return opaque_scan();
        }
        if (excluded_entry) {
            if (link) {
                return opaque_scan();
            }
            if (iterator->is_directory(error)) {
                iterator.disable_recursion_pending();
            }
        } else if (!error) {
            const auto regular = iterator->is_regular_file(error);
            const auto directory =
                !error && native_search && !link && !regular && iterator->is_directory(error);
            if (directory && recursive) {
#if defined(_WIN32)
                if (unknown_directory_redirect(iterator->path())) {
                    return opaque_scan();
                }
#endif
                aliases.directories.insert(
                    physical_entries ? iterator->path()
                                     : aliases.root / iterator->path().lexically_relative(path)
                );
            }
            if (!error && (regular || directory)) {
                auto encoded = iterator->path().generic_u8string();
                if (directory) {
                    // Preserve directory versus file transitions at the same spelling.
                    encoded.push_back(u8'/');
                }
                const auto entry =
                    std::string_view(reinterpret_cast<const char*>(encoded.data()), encoded.size());
                if (!runtime::utf8_is_valid(entry)) {
                    return {.code = EILSEQ, .paths = {}};
                }
                paths.push(runtime::String::from_str(entry));
            } else if (link && recursive && !error && iterator->is_directory(error) && !error) {
                const auto spelling = std::filesystem::read_symlink(iterator->path(), error);
                if (error || spelling.empty()) {
                    return opaque_scan();
                }
                const auto physical = aliases.root / iterator->path().lexically_relative(path);
                aliases.links.emplace(physical, spelling);
                iterator.disable_recursion_pending();
            } else if (native_search) {
                return opaque_scan();
            }
        }
        if (!error) {
            if (!entering.empty() && !iterator.recursion_pending()) {
                entering.clear();
            }
            iterator.increment(error);
            if (!entering.empty() && !error) {
                observe_access(entering, &QueryObservations::directories);
            }
            if (error) {
                observe_status(entering.empty() ? path : entering, error);
            }
        } else {
            observe_status(iterator->path(), error);
        }
    }
    if (native_search && (error || !record_directory_aliases(aliases, excluded, paths))) {
        return opaque_scan();
    }
    std::ranges::sort(paths, {}, [](const auto& path) noexcept { return path.as_str(); });
    if (native_search) {
        // A v1 consumer would misinterpret an alias frame as a file path.
        paths.push(runtime::String::from_str(
            aliases.links.empty() ? native_search_paths : native_search_directory_aliases
        ));
    }
    return {.code = error.value(), .paths = std::move(paths)};
}

} // namespace

// A single directory level lets Carven callers prune before entering children.
auto entries(std::string_view root) noexcept -> PathsResult {
    if (root.find('\0') != std::string_view::npos) {
        return {.code = EINVAL, .paths = {}};
    }
    auto error = std::error_code();
    auto paths = runtime::Vector<runtime::String>();
    const auto native = path_from_utf8(root);
    auto iterator = std::filesystem::directory_iterator(native, error);
    if (!error) {
        observe_access(native, &QueryObservations::directories);
    }
    while (!error && iterator != std::filesystem::directory_iterator()) {
        const auto encoded = iterator->path().generic_u8string();
        const auto entry =
            std::string_view(reinterpret_cast<const char*>(encoded.data()), encoded.size());
        if (!runtime::utf8_is_valid(entry)) {
            return {.code = EILSEQ, .paths = {}};
        }
        paths.push(runtime::String::from_str(entry));
        iterator.increment(error);
    }
    if (error) {
        observe_status(native, error);
    }
    std::ranges::sort(paths, {}, [](const auto& path) noexcept { return path.as_str(); });
    return {.code = error.value(), .paths = std::move(paths)};
}

auto link_status(std::string_view path) noexcept -> StatusResult {
    if (path.find('\0') != std::string_view::npos) {
        return {.code = EINVAL, .kind = 0};
    }
    auto error = std::error_code();
    const auto native = path_from_utf8(path);
    const auto value = std::filesystem::symlink_status(native, error);
    observe_status(native, error, !error && !std::filesystem::exists(value), false);
    if (error == std::errc::no_such_file_or_directory) {
        return {.code = 0, .kind = 0};
    }
    if (error) {
        return {.code = error.value(), .kind = 0};
    }
    return {
        .code = 0,
        .kind = !std::filesystem::exists(value)       ? 0
            : std::filesystem::is_regular_file(value) ? 1
            : std::filesystem::is_directory(value)    ? 2
                                                      : 3
    };
}

auto files(std::string_view root, bool recursive, std::string_view excluded_root) noexcept
    -> PathsResult {
    return scan_files(root, recursive, excluded_root, false);
}

auto native_files(std::string_view root, bool recursive, std::string_view excluded_root) noexcept
    -> PathsResult {
    auto result = scan_files(root, recursive, excluded_root, true);
    if (result.code == 0 && !result.opaque && result.paths.empty()) {
        // Missing and excluded roots return without scanning any entries.
        result.paths.push(runtime::String::from_str(native_search_paths));
    }
    return result;
}

auto open(std::string_view path) noexcept -> OpenResult {
    // Reject the empty name before a host can resolve it to the current directory.
    if (path.empty()) {
        return {.reader = {}, .code = ENOENT};
    }
    if (path.find('\0') != std::string_view::npos) {
        return {.reader = {}, .code = EINVAL};
    }
    errno = 0;
    const auto native = path_from_utf8(path);
#if defined(_WIN32)
    std::FILE* file = nullptr;
    const auto code = ::_wfopen_s(&file, native.c_str(), L"rb");
    if (code != 0) {
        observe_open_failure(native, code);
        return {.reader = {}, .code = code};
    }
#else
    auto* file = std::fopen(native.c_str(), "rb");
#endif
    if (file == nullptr) {
        const auto code = io_error();
        observe_open_failure(native, code);
        return {.reader = {}, .code = code};
    }
    return {.reader = make_reader(file, native), .code = 0};
}

auto open_regular(std::string_view path) noexcept -> OpenResult {
    if (path.find('\0') != std::string_view::npos) {
        return {.reader = {}, .code = EINVAL};
    }
    const auto native = path_from_utf8(path);
    auto error = std::error_code();
    if (!std::filesystem::is_regular_file(native, error)) {
        observe_status(native, error);
        return {.reader = {}, .code = error ? error.value() : EINVAL};
    }
#if defined(_WIN32)
    auto result = open(path);
    if (result.code != 0) {
        return result;
    }
    const auto handle = reinterpret_cast<HANDLE>(
        ::_get_osfhandle(::_fileno(result.reader.state->file.get()))
    );
    auto info = FILE_STANDARD_INFO {};
    if (GetFileType(handle) != FILE_TYPE_DISK
        || !GetFileInformationByHandleEx(handle, FileStandardInfo, &info, sizeof(info))
        || info.Directory) {
        return {.reader = {}, .code = EINVAL};
    }
    return result;
#else
    // A replaced path may name a pipe. Open without blocking and check the
    // descriptor before attaching a reader that could consume input.
    const auto descriptor = ::open(native.c_str(), O_RDONLY | O_CLOEXEC | O_NONBLOCK | O_NOCTTY);
    if (descriptor < 0) {
        const auto code = io_error();
        observe_open_failure(native, code);
        return {.reader = {}, .code = code};
    }
    struct stat info {};
    const auto code = ::fstat(descriptor, &info) != 0 ? io_error()
        : S_ISREG(info.st_mode) ? 0
        : EINVAL;
    if (code != 0) {
        ::close(descriptor);
        observe_status(native, {});
        return {.reader = {}, .code = code};
    }
    auto* file = ::fdopen(descriptor, "rb");
    if (file == nullptr) {
        const auto open_error = io_error();
        ::close(descriptor);
        observe_open_failure(native, open_error);
        return {.reader = {}, .code = open_error};
    }
    return {.reader = make_reader(file, native), .code = 0};
#endif
}

auto lock_file(std::string_view path, bool exclusive, bool wait) noexcept -> OpenResult {
    if (path.find('\0') != std::string_view::npos) {
        return {.reader = {}, .code = EINVAL};
    }
    const auto native = path_from_utf8(path);
#if defined(_WIN32)
    const auto handle = ::CreateFileW(
        native.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr,
        OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT,
        nullptr
    );
    if (handle == INVALID_HANDLE_VALUE) {
        return {.reader = {}, .code = static_cast<std::int32_t>(::GetLastError())};
    }
    auto info = BY_HANDLE_FILE_INFORMATION {};
    if (::GetFileType(handle) != FILE_TYPE_DISK || !::GetFileInformationByHandle(handle, &info)
        || (info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))
        || info.nNumberOfLinks != 1) {
        ::CloseHandle(handle);
        return {.reader = {}, .code = EINVAL};
    }
    auto position = OVERLAPPED {};
    const auto flags = (wait ? 0 : LOCKFILE_FAIL_IMMEDIATELY)
        | (exclusive ? LOCKFILE_EXCLUSIVE_LOCK : 0);
    if (!::LockFileEx(handle, flags, 0, 1, 0, &position)) {
        const auto code = ::GetLastError();
        ::CloseHandle(handle);
        return {.reader = {}, .code = code == ERROR_LOCK_VIOLATION ? -1
            : static_cast<std::int32_t>(code)};
    }
    const auto descriptor = ::_open_osfhandle(
        reinterpret_cast<intptr_t>(handle), _O_RDWR | _O_BINARY | _O_NOINHERIT
    );
    if (descriptor < 0) {
        const auto code = io_error();
        ::CloseHandle(handle);
        return {.reader = {}, .code = code};
    }
    auto* file = ::_fdopen(descriptor, "r+b");
    if (file == nullptr) {
        const auto code = io_error();
        ::_close(descriptor);
        return {.reader = {}, .code = code};
    }
#else
    const auto descriptor = ::open(
        native.c_str(), O_RDWR | O_CREAT | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK | O_NOCTTY, 0666
    );
    if (descriptor < 0) {
        return {.reader = {}, .code = io_error()};
    }
    struct stat info {};
    if (::fstat(descriptor, &info) != 0 || !S_ISREG(info.st_mode) || info.st_nlink != 1) {
        ::close(descriptor);
        return {.reader = {}, .code = EINVAL};
    }
    int error = 0;
    do {
        const auto flags = (exclusive ? LOCK_EX : LOCK_SH) | (wait ? 0 : LOCK_NB);
        error = ::flock(descriptor, flags) == 0 ? 0 : errno;
    } while (error == EINTR);
    if (error != 0) {
        ::close(descriptor);
        return {.reader = {}, .code = error == EWOULDBLOCK || error == EAGAIN ? -1 : error};
    }
    auto* file = ::fdopen(descriptor, "r+b");
    if (file == nullptr) {
        const auto code = io_error();
        ::close(descriptor);
        return {.reader = {}, .code = code};
    }
#endif
    return {.reader = make_reader(file, native), .code = 0};
}

auto read(const Reader& reader, std::size_t limit) noexcept -> ReadResult {
    auto* file = reader.state->file.get();
    if (file == nullptr) {
        return {.bytes = {}, .code = EBADF};
    }
    if (limit == 0) {
        return {.bytes = {}, .code = EINVAL};
    }
    if (active_query != nullptr) {
        if (reader.state->observed_path.empty()) {
            active_query->complete = false;
        } else {
            record_path(active_query->files, reader.state->observed_path);
            if (!reader.state->physical_path.empty()) {
                record_path(active_query->files, reader.state->physical_path);
            }
        }
    }
    if (std::feof(file)) {
        return {.bytes = {}, .code = 0};
    }

    auto buffer = std::array<std::uint8_t, 65536>();
    errno = 0;
    const auto count = std::fread(buffer.data(), 1, std::min(limit, buffer.size()), file);
    if (std::ferror(file)) {
        if (active_query != nullptr) {
            active_query->complete = false;
        }
        return {.bytes = {}, .code = io_error()};
    }
    auto bytes = runtime::Vector<std::uint8_t>::from_slice(
        runtime::Slice<std::uint8_t>(buffer.data(), count)
    );
    return {.bytes = std::move(bytes), .code = 0};
}

auto size(const Reader& reader) noexcept -> std::uint64_t {
    constexpr auto unknown = std::numeric_limits<std::uint64_t>::max();
    auto* file = reader.state->file.get();
    if (file == nullptr) {
        return unknown;
    }
#if defined(_WIN32)
    const auto handle = reinterpret_cast<HANDLE>(::_get_osfhandle(::_fileno(file)));
    auto size = LARGE_INTEGER {};
    if (handle == INVALID_HANDLE_VALUE || GetFileType(handle) != FILE_TYPE_DISK
        || !GetFileSizeEx(handle, &size) || size.QuadPart < 0) {
        return unknown;
    }
    return static_cast<std::uint64_t>(size.QuadPart);
#else
    struct stat info {};
    if (::fstat(::fileno(file), &info) != 0 || !S_ISREG(info.st_mode) || info.st_size < 0) {
        return unknown;
    }
    return static_cast<std::uint64_t>(info.st_size);
#endif
}

auto close(const Reader& reader) noexcept -> std::int32_t {
    auto* file = reader.state->file.release();
    if (file == nullptr) {
        return 0;
    }
    errno = 0;
    return std::fclose(file) == 0 ? 0 : io_error();
}

namespace {

auto write_file(const std::filesystem::path& path, runtime::Slice<std::uint8_t> bytes) noexcept
    -> std::int32_t {
    if (bytes.size() > static_cast<std::size_t>(std::numeric_limits<std::streamsize>::max())) {
        return EFBIG;
    }
    errno = 0;
    auto file = std::ofstream(path, std::ios::binary | std::ios::trunc);
    if (!file) {
        return io_error();
    }
    if (!bytes.empty()) {
        file.write(
            reinterpret_cast<const char*>(bytes.data()),
            static_cast<std::streamsize>(bytes.size())
        );
    }
    file.close();
    return file.fail() ? io_error() : 0;
}

template<typename Write>
auto publish_file(
    const std::filesystem::path& destination,
    Write write,
    bool* created = nullptr
) noexcept -> std::int32_t {
    static auto sequence = std::atomic<std::uint64_t> {0};
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    // Reserving a sibling directory gives each writer an exclusive temporary path
    // on the same filesystem, even across independent processes.
    for (auto attempt = 0; attempt < 64; ++attempt) {
        const auto serial = sequence.fetch_add(1, std::memory_order_relaxed);
        const auto directory = destination.parent_path()
            / (".carven-write-" + std::to_string(stamp) + "-" + std::to_string(serial));
        auto error = std::error_code();
        if (!std::filesystem::create_directory(directory, error)) {
            if (error && error != std::errc::file_exists) {
                return error.value();
            }
            continue;
        }
        const auto temporary = directory / "content";
        auto result = write(temporary);
        if (result == 0) {
#if defined(_WIN32)
            if (MoveFileExW(
                    temporary.c_str(),
                    destination.c_str(),
                    created ? 0 : MOVEFILE_REPLACE_EXISTING
                )) {
                if (created) {
                    *created = true;
                }
            } else {
                const auto code = GetLastError();
                if (!created || (code != ERROR_ALREADY_EXISTS && code != ERROR_FILE_EXISTS)) {
                    result = static_cast<std::int32_t>(code);
                }
            }
#else
            if (created) {
#if defined(__APPLE__)
                if (::renamex_np(temporary.c_str(), destination.c_str(), RENAME_EXCL) == 0) {
                    *created = true;
                } else if (errno != EEXIST) {
                    result = errno;
                }
#else
                std::filesystem::create_hard_link(temporary, destination, error);
                *created = !error;
                if (error != std::errc::file_exists) {
                    result = error.value();
                }
#endif
            } else {
                std::filesystem::rename(temporary, destination, error);
                result = error.value();
            }
#endif
        }
        if (result != 0 || created) {
            std::filesystem::remove(temporary, error);
        }
        std::filesystem::remove(directory, error);
        return result;
    }
    return EEXIST;
}

auto same_contents(
    const std::filesystem::path& source,
    const std::filesystem::path& destination,
    std::error_code& error
) noexcept -> bool {
    const auto source_size = std::filesystem::file_size(source, error);
    if (error) {
        return false;
    }
    const auto destination_size = std::filesystem::file_size(destination, error);
    if (error || source_size != destination_size) {
        return false;
    }
    errno = 0;
    auto input = std::ifstream(source, std::ios::binary);
    auto existing = std::ifstream(destination, std::ios::binary);
    if (!input || !existing) {
        error = std::error_code(io_error(), std::generic_category());
        return false;
    }
    auto left = std::array<char, 65536>();
    auto right = std::array<char, 65536>();
    while (true) {
        errno = 0;
        input.read(left.data(), static_cast<std::streamsize>(left.size()));
        existing.read(right.data(), static_cast<std::streamsize>(right.size()));
        if (input.bad()
            || existing.bad()
            || (input.fail() && !input.eof())
            || (existing.fail() && !existing.eof())) {
            error = std::error_code(io_error(), std::generic_category());
            return false;
        }
        if (input.gcount() != existing.gcount()
            || std::memcmp(left.data(), right.data(), static_cast<std::size_t>(input.gcount()))
                != 0) {
            return false;
        }
        if (input.eof()) {
            return true;
        }
    }
}

} // namespace

auto write_bytes(std::string_view path, runtime::Slice<std::uint8_t> bytes) noexcept
    -> std::int32_t {
    if (path.find('\0') != std::string_view::npos) {
        return EINVAL;
    }
    return write_file(path_from_utf8(path), bytes);
}

auto write_atomic(std::string_view path, runtime::Slice<std::uint8_t> bytes) noexcept
    -> std::int32_t {
    if (path.find('\0') != std::string_view::npos) {
        return EINVAL;
    }
    const auto output = path_from_utf8(path);
    return publish_file(output, [&output, bytes](const auto& temporary) noexcept {
        auto error = std::error_code();
        const auto existing = std::filesystem::symlink_status(output, error);
        if (error && error != std::errc::no_such_file_or_directory) {
            return error.value();
        }
        const auto code = write_file(temporary, bytes);
        if (code || !std::filesystem::is_regular_file(existing)) {
            return code;
        }
        // Retain ordinary access permissions when replacing an existing file.
        const auto access = existing.permissions() & std::filesystem::perms::all;
        std::filesystem::permissions(temporary, access, error);
        return error.value();
    });
}

auto write_new(std::string_view path, runtime::Slice<std::uint8_t> bytes) noexcept -> CreateResult {
    if (path.find('\0') != std::string_view::npos) {
        return {.code = EINVAL, .created = false};
    }
    auto result = CreateResult {};
    result.code = publish_file(
        path_from_utf8(path),
        [bytes](const auto& temporary) noexcept { return write_file(temporary, bytes); },
        &result.created
    );
    return result;
}

auto copy_file_if_different(std::string_view source, std::string_view destination) noexcept
    -> CopyResult {
    if (source.find('\0') != std::string_view::npos
        || destination.find('\0') != std::string_view::npos) {
        return {.code = EINVAL, .copied = false};
    }
    const auto input = path_from_utf8(source);
    const auto output = path_from_utf8(destination);
    auto error = std::error_code();
    const auto input_status = std::filesystem::status(input, error);
    if (error) {
        return {.code = error.value(), .copied = false};
    }
    if (!std::filesystem::is_regular_file(input_status)) {
        return {
            .code = std::filesystem::is_directory(input_status) ? EISDIR : EINVAL,
            .copied = false
        };
    }
    const auto output_status = std::filesystem::symlink_status(output, error);
    if (error && error != std::errc::no_such_file_or_directory) {
        return {.code = error.value(), .copied = false};
    }
    error.clear();
    if (std::filesystem::is_regular_file(output_status)) {
        if (same_contents(input, output, error)) {
            return {.code = 0, .copied = false};
        }
        if (error) {
            return {.code = error.value(), .copied = false};
        }
    } else if (std::filesystem::is_directory(output_status)) {
        return {.code = EISDIR, .copied = false};
    }
    const auto code = publish_file(output, [&input](const auto& temporary) noexcept {
        auto error = std::error_code();
        const auto copied = std::filesystem::copy_file(input, temporary, error);
        return error ? error.value() : copied ? 0 : EIO;
    });
    return {.code = code, .copied = code == 0};
}

auto rename_replace(std::string_view source, std::string_view destination) noexcept -> std::int32_t {
    if (source.find('\0') != std::string_view::npos
        || destination.find('\0') != std::string_view::npos) {
        return EINVAL;
    }
    auto error = std::error_code();
    std::filesystem::rename(path_from_utf8(source), path_from_utf8(destination), error);
    return error.value();
}

auto rename_new(std::string_view source, std::string_view destination) noexcept -> CreateResult {
    if (source.find('\0') != std::string_view::npos
        || destination.find('\0') != std::string_view::npos) {
        return {.code = EINVAL, .created = false};
    }
    const auto from = path_from_utf8(source);
    const auto to = path_from_utf8(destination);
#if defined(_WIN32)
    if (MoveFileExW(from.c_str(), to.c_str(), 0)) {
        return {.code = 0, .created = true};
    }
    const auto error = GetLastError();
    auto status_error = std::error_code();
    const auto exists = error == ERROR_ALREADY_EXISTS || error == ERROR_FILE_EXISTS
        || (error == ERROR_ACCESS_DENIED
            && std::filesystem::exists(std::filesystem::symlink_status(to, status_error)));
    return {.code = exists ? 0 : static_cast<std::int32_t>(error), .created = false};
#elif defined(__APPLE__) || (defined(__linux__) && defined(SYS_renameat2))
#if defined(__APPLE__)
    const auto result = ::renamex_np(from.c_str(), to.c_str(), RENAME_EXCL);
#else
    const auto result = ::syscall(
        SYS_renameat2,
        AT_FDCWD,
        from.c_str(),
        AT_FDCWD,
        to.c_str(),
        RENAME_NOREPLACE
    );
#endif
    if (result == 0) {
        return {.code = 0, .created = true};
    }
    const auto error = errno;
    return {.code = error == EEXIST ? 0 : error, .created = false};
#else
    return {.code = ENOTSUP, .created = false};
#endif
}

auto read_link(std::string_view path) noexcept -> PathResult {
    if (path.find('\0') != std::string_view::npos) {
        return {.code = EINVAL, .path = {}};
    }
    auto error = std::error_code();
    const auto native = path_from_utf8(path);
    const auto target = std::filesystem::read_symlink(native, error);
    if (error == std::errc::invalid_argument) {
        // readlink on an existing non-link reports EINVAL.
        observe_status(native, {}, false, false);
    } else {
        observe_status(native, error, false, false);
    }
    if (error) {
        return {.code = error.value(), .path = {}};
    }
    const auto encoded = target.u8string();
    const auto value =
        std::string_view(reinterpret_cast<const char*>(encoded.data()), encoded.size());
    if (!runtime::utf8_is_valid(value)) {
        return {.code = EILSEQ, .path = {}};
    }
    return {.code = 0, .path = runtime::String::from_str(value)};
}

auto symlink_new(std::string_view target, std::string_view path) noexcept -> CreateResult {
    if (target.find('\0') != std::string_view::npos || path.find('\0') != std::string_view::npos) {
        return {.code = EINVAL, .created = false};
    }
    auto error = std::error_code();
    std::filesystem::create_symlink(path_from_utf8(target), path_from_utf8(path), error);
    const auto code = error == std::errc::file_exists ? 0 : error.value();
    return {.code = code, .created = !error};
}

auto status(std::string_view path) noexcept -> StatusResult {
    if (path.find('\0') != std::string_view::npos) {
        return {.code = EINVAL, .kind = 0};
    }
    auto error = std::error_code();
    const auto native = path_from_utf8(path);
    const auto value = std::filesystem::status(native, error);
    observe_status(native, error, !error && !std::filesystem::exists(value));
    if (error == std::errc::no_such_file_or_directory) {
        return {.code = 0, .kind = 0};
    }
    if (error) {
        return {.code = error.value(), .kind = 0};
    }
    return {
        .code = 0,
        .kind = !std::filesystem::exists(value)       ? 0
            : std::filesystem::is_regular_file(value) ? 1
            : std::filesystem::is_directory(value)    ? 2
                                                      : 3
    };
}

auto content_revision(std::string_view path) noexcept -> runtime::String {
#if defined(__APPLE__) && defined(O_NOFOLLOW_ANY)
    if (path.empty() || path.front() != '/' || path.find('\0') != std::string_view::npos) {
        return {};
    }
    const auto file = ::open(
        std::string(path).c_str(), O_RDONLY | O_CLOEXEC | O_NONBLOCK | O_NOFOLLOW_ANY
    );
    if (file == -1) {
        return {};
    }

    // Darwin packs attributes in bit order on four-byte boundaries. Read both
    // the volume and the object from the same open file across path replacements.
#pragma pack(push, 4)
    struct {
        std::uint32_t length;
        attribute_set_t returned;
        dev_t device;
        fsobj_type_t kind;
        // Opaque across both fsobj_id_t and a volume's 64-bit object IDs.
        std::uint64_t permanent_id;
        timespec birth;
        std::uint32_t generation;
        attrreference_t name;
        char spelling[MAXPATHLEN];
    } object {};
    struct {
        std::uint32_t length;
        attribute_set_t returned;
        uuid_t id;
    } volume {};
#pragma pack(pop)
    auto attributes = attrlist {};
    attributes.bitmapcount = ATTR_BIT_MAP_COUNT;
    attributes.commonattr = ATTR_CMN_RETURNED_ATTRS | ATTR_CMN_DEVID | ATTR_CMN_OBJTYPE
        | ATTR_CMN_OBJPERMANENTID | ATTR_CMN_CRTIME | ATTR_CMN_GEN_COUNT | ATTR_CMN_FULLPATH;
    const auto observed = ::fgetattrlist(
        file, &attributes, &object, sizeof(object), FSOPT_ATTR_CMN_EXTENDED | FSOPT_PACK_INVAL_ATTRS
    ) == 0 && object.returned.commonattr == attributes.commonattr && object.kind == VREG
        && object.permanent_id != 0 && object.generation != 0 && full_spelling(object) == path;
    attributes.commonattr = ATTR_CMN_RETURNED_ATTRS;
    attributes.volattr = ATTR_VOL_INFO | ATTR_VOL_UUID;
    const auto identified = observed
        && ::fgetattrlist(file, &attributes, &volume, sizeof(volume), FSOPT_PACK_INVAL_ATTRS) == 0
        && (volume.returned.volattr & ATTR_VOL_UUID) && !uuid_is_null(volume.id);
    ::close(file);
    if (identified) {
        uuid_string_t id {};
        uuid_unparse_lower(volume.id, id);
        return runtime::String::from_str(
            std::string(id) + ":" + std::to_string(object.device) + ":"
            + std::to_string(object.permanent_id) + ":" + std::to_string(object.birth.tv_sec) + ":"
            + std::to_string(object.birth.tv_nsec) + ":" + std::to_string(object.generation)
        );
    }
#else
    (void)path;
#endif
    return {};
}

auto signature(std::string_view path) noexcept -> PathResult {
    if (path.find('\0') != std::string_view::npos) {
        return {.code = EINVAL, .path = {}};
    }
    auto text = std::string("fs-signature-v1");
    const auto append = [&text](auto value) noexcept {
        text.push_back(':');
        text.append(std::to_string(value));
    };
#if defined(_WIN32)
    const auto native = path_from_utf8(path);
    const auto handle = CreateFileW(
        native.c_str(),
        FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS,
        nullptr
    );
    if (handle == INVALID_HANDLE_VALUE) {
        const auto code = GetLastError();
        if (code == ERROR_FILE_NOT_FOUND || code == ERROR_PATH_NOT_FOUND) {
            observe_status(native, {}, true);
            return {.code = 0, .path = {}};
        }
        observe_status(
            native, std::error_code(static_cast<int>(code), std::system_category())
        );
        return {.code = static_cast<std::int32_t>(code), .path = {}};
    }
    auto identity = FILE_ID_INFO {};
    auto basic = FILE_BASIC_INFO {};
    auto standard = FILE_STANDARD_INFO {};
    const auto ok = GetFileInformationByHandleEx(handle, FileIdInfo, &identity, sizeof(identity))
        && GetFileInformationByHandleEx(handle, FileBasicInfo, &basic, sizeof(basic))
        && GetFileInformationByHandleEx(handle, FileStandardInfo, &standard, sizeof(standard));
    const auto code = ok ? ERROR_SUCCESS : GetLastError();
    CloseHandle(handle);
    if (!ok) {
        observe_status(
            native, std::error_code(static_cast<int>(code), std::system_category())
        );
        return {.code = static_cast<std::int32_t>(code), .path = {}};
    }
    auto low = std::uint64_t {};
    auto high = std::uint64_t {};
    std::memcpy(&low, identity.FileId.Identifier, sizeof(low));
    std::memcpy(&high, identity.FileId.Identifier + sizeof(low), sizeof(high));
    append(identity.VolumeSerialNumber);
    append(low);
    append(high);
    append(basic.FileAttributes);
    append(standard.EndOfFile.QuadPart);
    append(basic.LastWriteTime.QuadPart);
    append(basic.ChangeTime.QuadPart);
#else
    struct stat value {};
    const auto native = path_from_utf8(path);
    if (::stat(native.c_str(), &value) != 0) {
        const auto code = errno;
        observe_open_failure(native, code);
        if (code == ENOENT || code == ENOTDIR) {
            return {.code = 0, .path = {}};
        }
        return {.code = code, .path = {}};
    }
    append(value.st_dev);
    append(value.st_ino);
    append(value.st_mode);
    append(value.st_size);
#if defined(__APPLE__)
    append(value.st_mtimespec.tv_sec);
    append(value.st_mtimespec.tv_nsec);
    append(value.st_ctimespec.tv_sec);
    append(value.st_ctimespec.tv_nsec);
#else
    append(value.st_mtim.tv_sec);
    append(value.st_mtim.tv_nsec);
    append(value.st_ctim.tv_sec);
    append(value.st_ctim.tv_nsec);
#endif
#endif
    observe_status(native, {});
    return {.code = 0, .path = runtime::String::from_str(text)};
}

auto create_directory_new(std::string_view path) noexcept -> CreateResult {
    if (path.find('\0') != std::string_view::npos) {
        return {EINVAL, false};
    }
    auto error = std::error_code();
    const auto created = std::filesystem::create_directory(path_from_utf8(path), error);
    if (error == std::errc::file_exists) {
        return {0, false};
    }
    return {error.value(), created};
}

auto create_directories(std::string_view path) noexcept -> std::int32_t {
    if (path.find('\0') != std::string_view::npos) {
        return EINVAL;
    }
    auto error = std::error_code();
    std::filesystem::create_directories(path_from_utf8(path), error);
    return error.value();
}

} // namespace carven::standard::fs
