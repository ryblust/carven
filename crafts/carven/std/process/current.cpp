#include "current.hpp"

#include "path.hpp"

#include <carven/runtime/text/utf8.hpp>

#include <algorithm>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iterator>
#include <limits>
#include <string>
#include <system_error>
#include <thread>
#include <utility>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <corecrt_startup.h>
#include <windows.h>
#include <tlhelp32.h>
#elif defined(__APPLE__)
#include <crt_externs.h>
#include <mach-o/dyld.h>
#include <mach-o/loader.h>
#include <unistd.h>
#else
#include <unistd.h>
#if defined(__linux__)
#include <fstream>
#include <sys/stat.h>
#endif
#endif

namespace carven::standard::process {

auto TextResult::take_text() noexcept -> runtime::String {
    return std::move(text);
}

auto ArgumentsResult::take_arguments() noexcept -> runtime::Vector<runtime::String> {
    return std::move(arguments);
}

namespace {

auto path_result(const std::filesystem::path& path) noexcept -> TextResult {
    const auto encoded = path.generic_u8string();
    const auto text =
        std::string_view(reinterpret_cast<const char*>(encoded.data()), encoded.size());
    if (!runtime::utf8_is_valid(text)) {
        return {.code = EILSEQ, .text = {}};
    }
    return {.code = 0, .text = runtime::String::from_str(text)};
}

#if defined(_WIN32)
auto windows_text(std::wstring_view value) noexcept -> TextResult {
    if (value.empty()) {
        return {.code = 0, .text = {}};
    }
    if (value.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        return {.code = E2BIG, .text = {}};
    }
    const auto count = WideCharToMultiByte(
        CP_UTF8,
        WC_ERR_INVALID_CHARS,
        value.data(),
        static_cast<int>(value.size()),
        nullptr,
        0,
        nullptr,
        nullptr
    );
    if (count == 0) {
        return {.code = static_cast<std::int32_t>(GetLastError()), .text = {}};
    }
    auto text = std::string(static_cast<std::size_t>(count), '\0');
    if (WideCharToMultiByte(
            CP_UTF8,
            WC_ERR_INVALID_CHARS,
            value.data(),
            static_cast<int>(value.size()),
            text.data(),
            count,
            nullptr,
            nullptr
        )
        != count) {
        return {.code = static_cast<std::int32_t>(GetLastError()), .text = {}};
    }
    return {.code = 0, .text = runtime::String::from_utf8(std::move(text))};
}
#endif

} // namespace

auto arguments() noexcept -> ArgumentsResult {
    auto result = runtime::Vector<runtime::String>();
#if defined(_WIN32)
    const auto code = _configure_wide_argv(_crt_argv_unexpanded_arguments);
    if (code != 0) {
        return {.code = code, .arguments = {}};
    }
    for (auto index = 1; index < __argc; ++index) {
        auto text = windows_text(__wargv[index]);
        if (text.code != 0) {
            return {.code = text.code, .arguments = {}};
        }
        result.push(std::move(text.text));
    }
#elif defined(__APPLE__)
    const auto count = *_NSGetArgc();
    const auto values = *_NSGetArgv();
    for (auto index = 1; index < count; ++index) {
        const auto text = std::string_view(values[index]);
        if (!runtime::utf8_is_valid(text)) {
            return {.code = EILSEQ, .arguments = {}};
        }
        result.push(runtime::String::from_str(text));
    }
#elif defined(__linux__)
    auto input = std::ifstream("/proc/self/cmdline", std::ios::binary);
    if (!input) {
        return {.code = errno == 0 ? EIO : errno, .arguments = {}};
    }
    auto text = std::string();
    static_cast<void>(std::getline(input, text, '\0'));
    while (std::getline(input, text, '\0')) {
        if (!runtime::utf8_is_valid(text)) {
            return {.code = EILSEQ, .arguments = {}};
        }
        result.push(runtime::String::from_str(text));
    }
    if (input.bad()) {
        return {.code = errno == 0 ? EIO : errno, .arguments = {}};
    }
#else
    return {.code = ENOTSUP, .arguments = {}};
#endif
    return {.code = 0, .arguments = std::move(result)};
}

auto executable() noexcept -> TextResult {
#if defined(_WIN32)
    auto path = std::wstring(1024, L'\0');
    for (;;) {
        const auto count =
            GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (count == 0) {
            return {.code = static_cast<std::int32_t>(GetLastError()), .text = {}};
        }
        if (count < path.size()) {
            auto text = windows_text(std::wstring_view(path).substr(0, count));
            if (text.code != 0) {
                return text;
            }
            return path_result(detail::path_from_utf8(text.text.as_str()).lexically_normal());
        }
        if (path.size() > std::numeric_limits<DWORD>::max() / 2) {
            return {.code = E2BIG, .text = {}};
        }
        path.resize(path.size() * 2);
    }
#elif defined(__APPLE__)
    auto size = std::uint32_t {0};
    static_cast<void>(_NSGetExecutablePath(nullptr, &size));
    auto path = std::string(size, '\0');
    if (_NSGetExecutablePath(path.data(), &size) != 0) {
        return {.code = EIO, .text = {}};
    }
    auto error = std::error_code();
    const auto resolved = std::filesystem::canonical(path.c_str(), error);
    return error ? TextResult {.code = error.value(), .text = {}} : path_result(resolved);
#elif defined(__linux__)
    auto path = std::string(1024, '\0');
    for (;;) {
        const auto count = ::readlink("/proc/self/exe", path.data(), path.size());
        if (count < 0) {
            return {.code = errno, .text = {}};
        }
        if (static_cast<std::size_t>(count) < path.size()) {
            path.resize(static_cast<std::size_t>(count));
            if (!runtime::utf8_is_valid(path)) {
                return {.code = EILSEQ, .text = {}};
            }
            return {.code = 0, .text = runtime::String::from_utf8(std::move(path))};
        }
        path.resize(path.size() * 2);
    }
#else
    return {.code = ENOTSUP, .text = {}};
#endif
}

auto image_identity() noexcept -> runtime::String {
#if defined(__APPLE__)
    const auto* header = _NSGetMachExecuteHeader();
    if (header == nullptr || header->filetype != MH_EXECUTE) {
        return {};
    }
    const auto size = header->magic == MH_MAGIC_64 ? sizeof(mach_header_64)
        : header->magic == MH_MAGIC                ? sizeof(mach_header)
                                                   : 0;
    if (size == 0) {
        return {};
    }
    auto cursor = reinterpret_cast<const unsigned char*>(header) + size;
    auto remaining = static_cast<std::size_t>(header->sizeofcmds);
    for (std::uint32_t index = 0; index < header->ncmds; ++index) {
        auto command = load_command();
        if (remaining < sizeof(command)) {
            return {};
        }
        std::memcpy(&command, cursor, sizeof(command));
        if (command.cmdsize < sizeof(command) || command.cmdsize > remaining) {
            return {};
        }
        if (command.cmd == LC_UUID) {
            auto uuid = uuid_command();
            if (command.cmdsize != sizeof(uuid)) {
                return {};
            }
            std::memcpy(&uuid, cursor, sizeof(uuid));
            if (std::all_of(std::begin(uuid.uuid), std::end(uuid.uuid), [](auto byte) {
                    return byte == 0;
                })) {
                return {};
            }
            constexpr auto digits = "0123456789abcdef";
            auto identity = std::string("mach-o:");
            for (const auto byte : uuid.uuid) {
                identity.push_back(digits[byte >> 4]);
                identity.push_back(digits[byte & 0xf]);
            }
            return runtime::String::from_utf8(std::move(identity));
        }
        cursor += command.cmdsize;
        remaining -= command.cmdsize;
    }
#elif defined(__linux__)
    // Follow the running image, even if another build replaces its pathname.
    // Use the same file identity and timestamps as the native file provider.
    struct stat image {};
    if (::stat("/proc/self/exe", &image) != 0 || !S_ISREG(image.st_mode) || image.st_ino == 0) {
        return {};
    }
    auto identity = std::string("linux");
    const auto append = [&identity](auto value) noexcept {
        identity.push_back(':');
        identity.append(std::to_string(value));
    };
    append(image.st_dev);
    append(image.st_ino);
    append(image.st_size);
    append(image.st_mtim.tv_sec);
    append(image.st_mtim.tv_nsec);
    append(image.st_ctim.tv_sec);
    append(image.st_ctim.tv_nsec);
    return runtime::String::from_utf8(std::move(identity));
#endif
    return {};
}

auto find_executable(std::string_view name) noexcept -> TextResult {
    if (name.empty() || name.find('\0') != std::string_view::npos) {
        return {.code = EINVAL, .text = {}};
    }
    // Windows adds an executable extension below.
    // NOLINTNEXTLINE(misc-const-correctness)
    auto program = detail::path_from_utf8(name);
#if defined(_WIN32)
    if (!program.has_extension()) {
        program += ".exe";
    }
#endif
    const auto resolve = [](const std::filesystem::path& path) noexcept -> TextResult {
        auto error = std::error_code();
        if (!std::filesystem::is_regular_file(path, error)) {
            return {.code = error ? error.value() : ENOENT, .text = {}};
        }
#if !defined(_WIN32)
        if (::access(path.c_str(), X_OK) != 0) {
            return {.code = errno, .text = {}};
        }
#endif
        const auto absolute = std::filesystem::absolute(path, error).lexically_normal();
        return error ? TextResult {.code = error.value(), .text = {}} : path_result(absolute);
    };
    if (program.has_parent_path()) {
        return resolve(program);
    }
    const auto search = environment("PATH");
    if (search.code != 0) {
        return {.code = search.code, .text = {}};
    }
#if defined(_WIN32)
    constexpr auto separator = ';';
#else
    constexpr auto separator = ':';
#endif
    const auto paths = search.text.as_str();
    auto begin = std::size_t {0};
    while (begin <= paths.size()) {
        const auto end = paths.find(separator, begin);
        const auto part = paths.substr(begin, end == std::string_view::npos ? end : end - begin);
        auto found = resolve(detail::path_from_utf8(part) / program);
        if (found.code == 0) {
            return found;
        }
        if (end == std::string_view::npos) {
            break;
        }
        begin = end + 1;
    }
    return {.code = ENOENT, .text = {}};
}

auto operating_system() noexcept -> std::int32_t {
#if defined(_WIN32)
    return 0;
#elif defined(__APPLE__)
    return 1;
#elif defined(__linux__)
    return 2;
#else
    return 3;
#endif
}

auto environment(std::string_view name) noexcept -> TextResult {
    if (name.find('\0') != std::string_view::npos) {
        return {.code = EINVAL, .text = {}};
    }
#ifdef _WIN32
    if (name.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        return {.code = E2BIG, .text = {}};
    }
    const auto count = MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        name.data(),
        static_cast<int>(name.size()),
        nullptr,
        0
    );
    if (count == 0) {
        return {.code = static_cast<std::int32_t>(GetLastError()), .text = {}};
    }
    auto key = std::wstring(static_cast<std::size_t>(count), L'\0');
    if (MultiByteToWideChar(
            CP_UTF8,
            MB_ERR_INVALID_CHARS,
            name.data(),
            static_cast<int>(name.size()),
            key.data(),
            count
        )
        != count) {
        return {.code = static_cast<std::int32_t>(GetLastError()), .text = {}};
    }
    SetLastError(ERROR_SUCCESS);
    const auto length = GetEnvironmentVariableW(key.c_str(), nullptr, 0);
    if (length == 0) {
        const auto code = GetLastError();
        return {
            .code = code == ERROR_SUCCESS || code == ERROR_ENVVAR_NOT_FOUND
                ? 0
                : static_cast<std::int32_t>(code),
            .text = {}
        };
    }
    auto value = std::wstring(static_cast<std::size_t>(length), L'\0');
    SetLastError(ERROR_SUCCESS);
    const auto written = GetEnvironmentVariableW(key.c_str(), value.data(), length);
    if (written == 0) {
        return {.code = static_cast<std::int32_t>(GetLastError()), .text = {}};
    }
    if (written >= length || written > static_cast<DWORD>(std::numeric_limits<int>::max())) {
        return {.code = E2BIG, .text = {}};
    }
    return windows_text(std::wstring_view(value).substr(0, written));
#else
    const auto key = std::string(name);
    const auto* value = std::getenv(key.c_str());
    if (value && !runtime::utf8_is_valid(value)) {
        return {.code = EILSEQ, .text = {}};
    }
    return {.code = 0, .text = value ? runtime::String::from_str(value) : runtime::String()};
#endif
}

auto environment_set(std::string_view name) noexcept -> bool {
    if (name.empty() || name.find('\0') != std::string_view::npos) {
        return false;
    }
#if defined(_WIN32)
    const auto key = detail::path_from_utf8(name);
    SetLastError(ERROR_SUCCESS);
    return GetEnvironmentVariableW(key.c_str(), nullptr, 0) != 0 || GetLastError() == ERROR_SUCCESS;
#else
    const auto key = std::string(name);
    return std::getenv(key.c_str()) != nullptr;
#endif
}

auto process_id() noexcept -> std::uint32_t {
#if defined(_WIN32)
    return GetCurrentProcessId();
#else
    return static_cast<std::uint32_t>(::getpid());
#endif
}

auto parent_process_id() noexcept -> std::uint32_t {
#if defined(_WIN32)
    const auto snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }
    PROCESSENTRY32W entry {};
    entry.dwSize = sizeof(entry);
    auto parent = DWORD {};
    const auto current = GetCurrentProcessId();
    for (auto found = Process32FirstW(snapshot, &entry); found;
         found = Process32NextW(snapshot, &entry)) {
        if (entry.th32ProcessID == current) {
            parent = entry.th32ParentProcessID;
            break;
        }
    }
    CloseHandle(snapshot);
    return parent;
#else
    return static_cast<std::uint32_t>(::getppid());
#endif
}

auto parallelism() noexcept -> std::int32_t {
    return static_cast<std::int32_t>(
        std::clamp(std::thread::hardware_concurrency(), 1u, static_cast<unsigned int>(INT_MAX))
    );
}

} // namespace carven::standard::process
