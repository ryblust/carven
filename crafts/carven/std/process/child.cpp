#include "native.hpp"

#include <carven/runtime/execution/clock.hpp>
#include <carven/runtime/execution/execution.hpp>
#include <carven/runtime/io/stream.hpp>
#include <carven/runtime/text/utf8.hpp>

#include <algorithm>
#include <array>
#include <cerrno>
#include <chrono>
#include <climits>
#include <coroutine>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#if defined(_WIN32)
#include "path.hpp"
#else
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <spawn.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#if defined(__linux__)
#include <sys/syscall.h>
#if defined(__GLIBC__)
#include <gnu/libc-version.h>

// Older GNU sysroots do not declare these optional actions. Resolve them
// through the loader without making either one a load-time requirement.
extern "C" int posix_spawn_file_actions_addchdir_np(
    posix_spawn_file_actions_t*, const char*
) noexcept __attribute__((weak));
extern "C" int posix_spawn_file_actions_addchdir(
    posix_spawn_file_actions_t*, const char*
) noexcept __attribute__((weak));
#endif
#elif defined(__APPLE__)
#include <crt_externs.h>
#include <sys/event.h>
#endif
#endif

namespace carven::standard::process {

class State final {
public:
#if !defined(_WIN32)
    int socket = -1;
    pid_t pid = -1;
#else
    HANDLE process = nullptr;
    HANDLE input = nullptr;
    HANDLE output = nullptr;
#endif
    bool input_closed = false;
    bool reading = false;
    bool writing = false;
    bool waiting = false;
    std::optional<int> status;
    ~State() noexcept;
};

State::~State() noexcept {
#if !defined(_WIN32)
    if (socket >= 0) {
        ::close(socket);
    }
    if (pid > 0 && !status) {
        ::kill(pid, SIGKILL);
        int value;
        while (::waitpid(pid, &value, 0) < 0 && errno == EINTR) {
        }
    }
#else
    if (input) {
        CloseHandle(input);
    }
    if (output) {
        CloseHandle(output);
    }
    if (process) {
        if (!status) {
            TerminateProcess(process, 1);
            WaitForSingleObject(process, INFINITE);
        }
        CloseHandle(process);
    }
#endif
}

namespace {

namespace async = runtime::execution;

#if defined(_WIN32)
struct HandleCloser final {
    auto operator()(void* handle) const noexcept -> void;
};

auto HandleCloser::operator()(void* handle) const noexcept -> void {
    CloseHandle(handle);
}

using OwnedHandle = std::unique_ptr<void, HandleCloser>;

// Preserve inherited entries, including per-drive entries beginning with '='.
// Windows environment keys are ordered and compared without case distinctions.
auto windows_environment(
    std::span<const std::string> variables,
    std::wstring& block
) noexcept -> std::int32_t {
    if (variables.empty()) {
        return 0;
    }
    const auto key = [](std::wstring_view entry) noexcept {
        return entry.substr(0, entry.find(L'=', 1));
    };
    const auto compare = [](std::wstring_view left, std::wstring_view right) noexcept {
        return CompareStringOrdinal(
            left.data(),
            static_cast<int>(left.size()),
            right.data(),
            static_cast<int>(right.size()),
            TRUE
        );
    };
    auto replacements = std::vector<std::wstring>();
    replacements.reserve(variables.size());
    for (const auto& variable : variables) {
        if (variable.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
            return E2BIG;
        }
        const auto length = static_cast<int>(variable.size());
        const auto count = MultiByteToWideChar(
            CP_UTF8, MB_ERR_INVALID_CHARS, variable.data(), length, nullptr, 0
        );
        if (count == 0) {
            return static_cast<std::int32_t>(GetLastError());
        }
        auto replacement = std::wstring(static_cast<std::size_t>(count), L'\0');
        if (!MultiByteToWideChar(
                CP_UTF8,
                MB_ERR_INVALID_CHARS,
                variable.data(),
                length,
                replacement.data(),
                count
            )) {
            return static_cast<std::int32_t>(GetLastError());
        }
        const auto prior = std::ranges::find_if(replacements, [&](const auto& entry) noexcept {
            return compare(key(entry), key(replacement)) == CSTR_EQUAL;
        });
        if (prior == replacements.end()) {
            replacements.push_back(std::move(replacement));
        } else {
            *prior = std::move(replacement);
        }
    }
    const auto inherited = GetEnvironmentStringsW();
    if (!inherited) {
        return static_cast<std::int32_t>(GetLastError());
    }
    auto entries = std::vector<std::wstring_view>(replacements.begin(), replacements.end());
    for (const auto* next = inherited; *next;) {
        const auto entry = std::wstring_view(next);
        if (std::ranges::none_of(replacements, [&](const auto& replacement) noexcept {
                return compare(key(entry), key(replacement)) == CSTR_EQUAL;
            })) {
            entries.push_back(entry);
        }
        next += entry.size() + 1;
    }
    std::ranges::sort(entries, [&](auto left, auto right) noexcept {
        return compare(key(left), key(right)) == CSTR_LESS_THAN;
    });
    for (const auto entry : entries) {
        block.append(entry);
        block.push_back(L'\0');
    }
    block.push_back(L'\0');
    FreeEnvironmentStringsW(inherited);
    return 0;
}

auto duplicate_handle(HANDLE source) noexcept -> OwnedHandle {
    auto duplicate = HANDLE();
    if (!DuplicateHandle(
            GetCurrentProcess(),
            source,
            GetCurrentProcess(),
            &duplicate,
            0,
            TRUE,
            DUPLICATE_SAME_ACCESS
        )) {
        return {};
    }
    return OwnedHandle(duplicate);
}

auto inherited_handle(DWORD standard) noexcept -> OwnedHandle {
    const auto source = GetStdHandle(standard);
    if (!source || source == INVALID_HANDLE_VALUE) {
        auto attributes = SECURITY_ATTRIBUTES {
            .nLength = sizeof(SECURITY_ATTRIBUTES),
            .lpSecurityDescriptor = nullptr,
            .bInheritHandle = TRUE
        };
        const auto handle = CreateFileW(
            L"NUL",
            standard == STD_INPUT_HANDLE ? GENERIC_READ : GENERIC_WRITE,
            FILE_SHARE_READ | FILE_SHARE_WRITE,
            &attributes,
            OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,
            nullptr
        );
        return OwnedHandle(handle == INVALID_HANDLE_VALUE ? nullptr : handle);
    }
    return duplicate_handle(source);
}

auto output_file(std::string_view path) noexcept -> OwnedHandle {
    auto attributes = SECURITY_ATTRIBUTES {
        .nLength = sizeof(SECURITY_ATTRIBUTES),
        .lpSecurityDescriptor = nullptr,
        .bInheritHandle = TRUE
    };
    const auto handle = CreateFileW(
        detail::path_from_utf8(path).c_str(),
        GENERIC_WRITE,
        FILE_SHARE_READ,
        &attributes,
        CREATE_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    return OwnedHandle(handle == INVALID_HANDLE_VALUE ? nullptr : handle);
}
#else

// Keep the launch contract independent of the libc selected by the target sysroot.
struct Launch {
    char** argv;
    char** envp;
    int channel;
    int diagnostics;
    std::string directory;
    std::string output;
    std::string error;
};

#if defined(__linux__) && defined(__GLIBC__)
// Before glibc 2.24, a failed exec could look like a successful launch
// followed by exit 127. Check the running libc, not the build sysroot.
auto spawn_reports_errors() noexcept -> bool {
    const auto* version = ::gnu_get_libc_version();
    char* end = nullptr;
    const auto major = std::strtol(version, &end, 10);
    return *end == '.' && (major > 2 || (major == 2 && std::strtol(end + 1, nullptr, 10) >= 24));
}

auto executable_paths(std::string_view program) -> std::vector<std::string> {
    if (program.find('/') != std::string_view::npos) {
        return {};
    }
    const auto* path = ::getenv("PATH");
    auto rest = std::string_view(path ? path : "/bin:/usr/bin");
    auto paths = std::vector<std::string>();
    for (;;) {
        const auto end = rest.find(':');
        const auto prefix = rest.substr(0, end);
        auto& candidate = paths.emplace_back(prefix);
        if (!prefix.empty()) {
            candidate += '/';
        }
        candidate += program;
        if (end == std::string_view::npos) {
            return paths;
        }
        rest.remove_prefix(end + 1);
    }
}

// Only async-signal-safe calls between fork and exec. Redirections are opened
// relative to the caller; relative executable paths resolve after chdir.
auto redirect_file(const char* path, int target) noexcept -> int {
    const auto fd = ::open(path, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) {
        return errno;
    }
    if (fd == target) {
        return 0;
    }
    const auto code = ::dup2(fd, target) < 0 ? errno : 0;
    ::close(fd);
    return code;
}

auto execute_child(
    const Launch& request,
    const std::vector<std::string>& paths,
    bool shared
) noexcept -> int {
    if (request.channel >= 0) {
        if (::dup2(request.channel, STDIN_FILENO) < 0
            || ::dup2(request.channel, STDOUT_FILENO) < 0) {
            return errno;
        }
    }
    if (request.diagnostics >= 0 && ::dup2(request.diagnostics, STDERR_FILENO) < 0) {
        return errno;
    }
    if (!request.output.empty()) {
        if (const auto code = redirect_file(request.output.c_str(), STDOUT_FILENO)) {
            return code;
        }
    }
    if (shared) {
        if (::dup2(STDOUT_FILENO, STDERR_FILENO) < 0) {
            return errno;
        }
    } else if (!request.error.empty()) {
        if (const auto code = redirect_file(request.error.c_str(), STDERR_FILENO)) {
            return code;
        }
    }
    if (!request.directory.empty() && ::chdir(request.directory.c_str()) < 0) {
        return errno;
    }
    if (paths.empty()) {
        ::execve(request.argv[0], request.argv, request.envp);
        return errno;
    }
    auto result = ENOENT;
    for (const auto& path : paths) {
        ::execve(path.c_str(), request.argv, request.envp);
        const auto code = errno;
        if (code == EACCES) {
            result = EACCES;
        } else if (code != ENOENT && code != ENOTDIR) {
            return code;
        }
    }
    return result;
}

auto fork_child(const Launch& request, pid_t& child) noexcept -> int {
    const auto paths = executable_paths(request.argv[0]);
    const auto shared = !request.error.empty() && request.error == request.output;
    int errors[2];
    if (::pipe2(errors, O_CLOEXEC) < 0) {
        return errno;
    }
    // Stdio may be closed in the parent. Never overwrite the error writer.
    if (errors[1] <= STDERR_FILENO) {
        const auto fd = ::fcntl(errors[1], F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
        const auto code = errno;
        ::close(errors[1]);
        if (fd < 0) {
            ::close(errors[0]);
            return code;
        }
        errors[1] = fd;
    }
    child = ::fork();
    if (child == 0) {
        ::close(errors[0]);
        const auto code = execute_child(request, paths, shared);
        while (::write(errors[1], &code, sizeof(code)) < 0 && errno == EINTR) {
        }
        ::_exit(127);
    }
    auto code = errno;
    ::close(errors[1]);
    if (child < 0) {
        ::close(errors[0]);
        return code;
    }

    // A successful exec closes the writer. A single int fits in PIPE_BUF.
    ssize_t count;
    do {
        count = ::read(errors[0], &code, sizeof(code));
    } while (count < 0 && errno == EINTR);
    const auto read_error = errno;
    ::close(errors[0]);
    if (count == 0) {
        return 0;
    }
    if (count != sizeof(code)) {
        code = count < 0 ? read_error : EIO;
        ::kill(child, SIGKILL);
    }
    while (::waitpid(child, nullptr, 0) < 0 && errno == EINTR) {
    }
    return code;
}

#endif

auto launch_child(const Launch& request, pid_t& child) noexcept -> int {
#if defined(__linux__) && defined(__GLIBC__)
    static const auto spawn = spawn_reports_errors();
    const auto change_directory = ::posix_spawn_file_actions_addchdir_np
        ? ::posix_spawn_file_actions_addchdir_np
        : ::posix_spawn_file_actions_addchdir;
    // Decide before opening redirects. Never retry an actual spawn failure.
    if (!spawn || (!request.directory.empty() && !change_directory)) {
        return fork_child(request, child);
    }
#elif defined(__APPLE__) && __ENVIRONMENT_MAC_OS_X_VERSION_MIN_REQUIRED__ >= 260000
    constexpr auto change_directory = ::posix_spawn_file_actions_addchdir;
#else
    constexpr auto change_directory = ::posix_spawn_file_actions_addchdir_np;
#endif
    posix_spawn_file_actions_t actions;
    auto code = ::posix_spawn_file_actions_init(&actions);
    if (code != 0) {
        return code;
    }
    if (request.channel >= 0) {
        code = ::posix_spawn_file_actions_adddup2(&actions, request.channel, STDIN_FILENO);
        if (code == 0) {
            code = ::posix_spawn_file_actions_adddup2(&actions, request.channel, STDOUT_FILENO);
        }
    }
    if (code == 0 && request.diagnostics >= 0) {
        code = ::posix_spawn_file_actions_adddup2(&actions, request.diagnostics, STDERR_FILENO);
    }
    constexpr auto flags = O_WRONLY | O_CREAT | O_TRUNC;
    if (code == 0 && !request.output.empty()) {
        code = ::posix_spawn_file_actions_addopen(
            &actions,
            STDOUT_FILENO,
            request.output.c_str(),
            flags,
            0666
        );
    }
    if (code == 0 && !request.error.empty()) {
        if (request.error == request.output) {
            code = ::posix_spawn_file_actions_adddup2(&actions, STDOUT_FILENO, STDERR_FILENO);
        } else {
            code = ::posix_spawn_file_actions_addopen(
                &actions,
                STDERR_FILENO,
                request.error.c_str(),
                flags,
                0666
            );
        }
    }
    if (code == 0 && !request.directory.empty()) {
        code = change_directory(&actions, request.directory.c_str());
    }
    if (code == 0) {
        code =
            ::posix_spawnp(&child, request.argv[0], &actions, nullptr, request.argv, request.envp);
    }
    ::posix_spawn_file_actions_destroy(&actions);
    return code;
}

// Both socket endpoints are private. Only the child's stdio copies survive exec.
auto open_channel(int (&sockets)[2]) noexcept -> int {
#if defined(__linux__)
    constexpr auto type = SOCK_STREAM | SOCK_CLOEXEC;
#else
    constexpr auto type = SOCK_STREAM;
#endif
    if (::socketpair(AF_UNIX, type, 0, sockets) < 0) {
        return errno;
    }
    for (auto& socket : sockets) {
        if (socket <= STDERR_FILENO) {
            const auto fd = ::fcntl(socket, F_DUPFD_CLOEXEC, STDERR_FILENO + 1);
            if (fd < 0) {
                return errno;
            }
            ::close(socket);
            socket = fd;
        }
#if !defined(__linux__)
        if (::fcntl(socket, F_SETFD, FD_CLOEXEC) < 0) {
            return errno;
        }
#endif
    }
    return 0;
}
#endif

struct Spawned final {
    Handle process;
    std::int32_t code;
};

auto spawn_impl(
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view directory,
    bool inherited,
    std::string_view output = {},
    std::string_view error = {},
    std::span<std::string> variables = {},
    State* diagnostics = nullptr
) noexcept -> Spawned {
    if (program.empty()
        || program.find('\0') != std::string_view::npos
        || directory.find('\0') != std::string_view::npos
        || output.find('\0') != std::string_view::npos
        || error.find('\0') != std::string_view::npos) {
        return {.process = {}, .code = EINVAL};
    }
#if defined(_WIN32)
    auto environment = std::wstring();
    if (const auto code = windows_environment(variables, environment); code != 0) {
        return {.process = {}, .code = code};
    }
    auto command = std::string();
    const auto quote = [&](std::string_view value) noexcept {
        command += '"';
        auto slashes = std::size_t();
        for (const auto character : value) {
            if (character == '\\') {
                ++slashes;
                continue;
            }
            command.append(character == '"' ? slashes * 2 + 1 : slashes, '\\');
            slashes = 0;
            command += character;
        }
        command.append(slashes * 2, '\\');
        command += '"';
    };
    quote(program);
    for (const auto& argument : arguments) {
        if (argument.as_str().find('\0') != std::string_view::npos) {
            return {.process = {}, .code = EINVAL};
        }
        command += ' ';
        quote(argument.as_str());
    }
    if (command.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        return {.process = {}, .code = E2BIG};
    }
    const auto count = MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        command.data(),
        static_cast<int>(command.size()),
        nullptr,
        0
    );
    if (!count) {
        return {.process = {}, .code = EINVAL};
    }
    if (count > 32766) {
        return {.process = {}, .code = E2BIG};
    }
    auto wide = std::wstring(static_cast<std::size_t>(count), L'\0');
    MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        command.data(),
        static_cast<int>(command.size()),
        wide.data(),
        count
    );
    if (!runtime::utf8_is_valid(directory)
        || !runtime::utf8_is_valid(output)
        || !runtime::utf8_is_valid(error)) {
        return {.process = {}, .code = EILSEQ};
    }
    const auto cwd = detail::path_from_utf8(directory);
    auto state = std::make_shared<State>();
    auto child_input = OwnedHandle();
    auto child_output = OwnedHandle();
    if (inherited) {
        child_input = inherited_handle(STD_INPUT_HANDLE);
        if (!child_input) {
            return {.process = {}, .code = static_cast<std::int32_t>(GetLastError())};
        }
        child_output = output.empty() ? inherited_handle(STD_OUTPUT_HANDLE) : output_file(output);
        if (!child_output) {
            return {.process = {}, .code = static_cast<std::int32_t>(GetLastError())};
        }
    } else {
        HANDLE reader;
        HANDLE writer;
        if (!CreatePipe(&reader, &writer, nullptr, 0)) {
            return {.process = {}, .code = static_cast<std::int32_t>(GetLastError())};
        }
        child_input.reset(reader);
        state->input = writer;
        if (!CreatePipe(&reader, &writer, nullptr, 0)) {
            return {.process = {}, .code = static_cast<std::int32_t>(GetLastError())};
        }
        state->output = reader;
        child_output.reset(writer);
        if (!SetHandleInformation(child_input.get(), HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT)
            || !SetHandleInformation(
                child_output.get(),
                HANDLE_FLAG_INHERIT,
                HANDLE_FLAG_INHERIT
            )) {
            return {.process = {}, .code = static_cast<std::int32_t>(GetLastError())};
        }
    }
    auto child_error = OwnedHandle();
    if (diagnostics) {
        HANDLE writer;
        if (!CreatePipe(&diagnostics->output, &writer, nullptr, 0)) {
            return {.process = {}, .code = static_cast<std::int32_t>(GetLastError())};
        }
        child_error.reset(writer);
        if (!SetHandleInformation(writer, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT)) {
            return {.process = {}, .code = static_cast<std::int32_t>(GetLastError())};
        }
    } else {
        child_error = error.empty() ? inherited_handle(STD_ERROR_HANDLE)
            : error == output       ? duplicate_handle(child_output.get())
                                    : output_file(error);
    }
    if (!child_error) {
        return {.process = {}, .code = static_cast<std::int32_t>(GetLastError())};
    }
    auto startup = STARTUPINFOEXW {};
    startup.StartupInfo.cb = sizeof(startup);
    startup.StartupInfo.dwFlags = STARTF_USESTDHANDLES;
    startup.StartupInfo.hStdInput = child_input.get();
    startup.StartupInfo.hStdOutput = child_output.get();
    startup.StartupInfo.hStdError = child_error.get();

    // Inherit exactly this child's stdio. Other live children must not keep its
    // pipes open, even when several process operations coexist.
    auto attribute_size = SIZE_T();
    InitializeProcThreadAttributeList(nullptr, 1, 0, &attribute_size);
    auto attributes = std::vector<std::uintptr_t>(
        (attribute_size + sizeof(std::uintptr_t) - 1) / sizeof(std::uintptr_t)
    );
    startup.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(attributes.data());
    if (!InitializeProcThreadAttributeList(startup.lpAttributeList, 1, 0, &attribute_size)) {
        return {.process = {}, .code = static_cast<std::int32_t>(GetLastError())};
    }
    auto handles = std::array {child_input.get(), child_output.get(), child_error.get()};
    if (!UpdateProcThreadAttribute(
            startup.lpAttributeList,
            0,
            PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
            handles.data(),
            handles.size() * sizeof(HANDLE),
            nullptr,
            nullptr
        )) {
        const auto code = GetLastError();
        DeleteProcThreadAttributeList(startup.lpAttributeList);
        return {.process = {}, .code = static_cast<std::int32_t>(code)};
    }
    auto info = PROCESS_INFORMATION {};
    const auto started = CreateProcessW(
        nullptr,
        wide.data(),
        nullptr,
        nullptr,
        TRUE,
        EXTENDED_STARTUPINFO_PRESENT | (environment.empty() ? 0 : CREATE_UNICODE_ENVIRONMENT),
        environment.empty() ? nullptr : environment.data(),
        directory.empty() ? nullptr : cwd.c_str(),
        &startup.StartupInfo,
        &info
    );
    const auto start_error = GetLastError();
    DeleteProcThreadAttributeList(startup.lpAttributeList);
    if (!started) {
        return {.process = {}, .code = static_cast<std::int32_t>(start_error)};
    }
    CloseHandle(info.hThread);
    state->process = info.hProcess;
    return {.process = {.state = std::move(state)}, .code = 0};
#else
    auto owned = std::vector<std::string> {std::string(program)};
    for (const auto& argument : arguments) {
        if (argument.as_str().find('\0') != std::string_view::npos) {
            return {.process = {}, .code = EINVAL};
        }
        owned.emplace_back(argument.as_str());
    }
    auto argv = std::vector<char*>();
    for (auto& argument : owned) {
        argv.push_back(argument.data());
    }
    argv.push_back(nullptr);
    auto environment = std::vector<char*>();
    auto envp = environ;
    if (!variables.empty()) {
        for (auto entry = environ; entry && *entry; ++entry) {
            if (std::ranges::none_of(variables, [&](const auto& variable) noexcept {
                    const auto prefix =
                        std::string_view(variable).substr(0, variable.find('=') + 1);
                    return std::string_view(*entry).starts_with(prefix);
                })) {
                environment.push_back(*entry);
            }
        }
        for (auto& variable : variables) {
            environment.push_back(variable.data());
        }
        environment.push_back(nullptr);
        envp = environment.data();
    }

    int sockets[2] = {-1, -1};
    auto child = pid_t(-1);
    int errors[2] = {-1, -1};
    auto code = inherited ? 0 : open_channel(sockets);
    if (!code && diagnostics) {
        code = open_channel(errors);
        diagnostics->socket = errors[0];
        if (!code) {
            const auto flags = ::fcntl(errors[0], F_GETFL);
            if (flags < 0 || ::fcntl(errors[0], F_SETFL, flags | O_NONBLOCK) < 0) {
                code = errno;
            }
        }
    }
    if (code == 0) {
        const auto request = Launch {
            .argv = argv.data(),
            .envp = envp,
            .channel = sockets[1],
            .diagnostics = errors[1],
            .directory = std::string(directory),
            .output = std::string(output),
            .error = std::string(error),
        };
        code = launch_child(request, child);
    }
    if (errors[1] >= 0) {
        ::close(errors[1]);
    }
    if (sockets[1] >= 0) {
        ::close(sockets[1]);
    }
    if (code != 0) {
        if (sockets[0] >= 0) {
            ::close(sockets[0]);
        }
        return {.process = {}, .code = code};
    }
    auto state = std::make_shared<State>();
    state->pid = child;
    state->socket = sockets[0];
    if (inherited) {
        return {.process = {.state = std::move(state)}, .code = 0};
    }
    const auto flags = ::fcntl(state->socket, F_GETFL);
    if (flags < 0 || ::fcntl(state->socket, F_SETFL, flags | O_NONBLOCK) < 0) {
        return {.process = {}, .code = errno};
    }
#if defined(SO_NOSIGPIPE)
    const auto enabled = 1;
    if (::setsockopt(state->socket, SOL_SOCKET, SO_NOSIGPIPE, &enabled, sizeof(enabled)) < 0) {
        return {.process = {}, .code = errno};
    }
#endif
    return {.process = {.state = std::move(state)}, .code = 0};
#endif
}

} // namespace

auto spawn(
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view directory
) noexcept -> SpawnResult {
    auto child = spawn_impl(program, arguments, directory, false);
    return {child.code, {std::move(child.process), {}}};
}

// The second handle owns just the stderr reader. Both streams use the same
// asynchronous read operation, with independent pending reads and cancellation.
auto spawn_captured(
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view directory
) noexcept -> CaptureResult {
    auto stream = std::make_shared<State>();
    auto child = spawn_impl(program, arguments, directory, false, {}, {}, {}, stream.get());
    return {child.code, {std::move(child.process), {Handle {std::move(stream)}, {}}}};
}

auto spawn_redirected(
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view directory,
    std::string_view output,
    std::string_view error
) noexcept -> SpawnResult {
    auto child = spawn_impl(program, arguments, directory, true, output, error);
    return {child.code, {std::move(child.process), {}}};
}

namespace {

struct Poll final {
    std::int32_t code;
    bool done;
    std::int32_t status;
};

enum class ExitWait { Poll, Block };

auto exit_status(const Handle& process, ExitWait mode) noexcept -> Poll {
    if (!process.state) {
        return {.code = EBADF, .done = false, .status = 0};
    }
    auto& state = *process.state;
    if (state.status) {
        return {.code = 0, .done = true, .status = *state.status};
    }
#if defined(_WIN32)
    const auto ready = WaitForSingleObject(state.process, mode == ExitWait::Block ? INFINITE : 0);
    if (ready == WAIT_TIMEOUT) {
        return {.code = 0, .done = false, .status = 0};
    }
    auto status = DWORD();
    if (ready != WAIT_OBJECT_0 || !GetExitCodeProcess(state.process, &status)) {
        return {.code = static_cast<std::int32_t>(GetLastError()), .done = false, .status = 0};
    }
    state.status = static_cast<std::int32_t>(status);
#else
    int status;
    const auto flags = mode == ExitWait::Block ? 0 : WNOHANG;
    pid_t result;
    do {
        result = ::waitpid(state.pid, &status, flags);
    } while (result < 0 && errno == EINTR && mode == ExitWait::Block);
    if (result == 0 || (result < 0 && errno == EINTR)) {
        return {.code = 0, .done = false, .status = 0};
    }
    if (result < 0) {
        return {.code = errno, .done = false, .status = 0};
    }
    state.status = WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status);
#endif
    return {.code = 0, .done = true, .status = *state.status};
}

#if defined(__linux__)
// Old GNU sysroots predate pidfd_open. On Linux x86-64 LP64 its syscall
// number is stable even when the build headers omit it.
auto exit_descriptor(pid_t pid) noexcept -> int {
#if defined(SYS_pidfd_open)
    return static_cast<int>(::syscall(SYS_pidfd_open, pid, 0U));
#elif defined(__x86_64__) && defined(__LP64__)
    return static_cast<int>(::syscall(434, pid, 0U));
#else
    (void)pid;
    return -1;
#endif
}

// Observe only children in this group. A partial set cannot safely block.
// Close descriptors before returning to the caller, including on fallback.
auto wait_for_exit_event(std::span<const Handle> processes) noexcept -> std::optional<Exit> {
    auto descriptors = std::vector<pollfd>();
    descriptors.reserve(processes.size());
    for (const auto& process : processes) {
        const auto fd = exit_descriptor(process.state->pid);
        if (fd < 0) {
            break;
        }
        descriptors.push_back({.fd = fd, .events = POLLIN, .revents = 0});
    }
    auto received = 0;
    if (descriptors.size() == processes.size()) {
        do {
            received = ::poll(descriptors.data(), descriptors.size(), -1);
        } while (received < 0 && errno == EINTR);
    }
    for (const auto& descriptor : descriptors) {
        ::close(descriptor.fd);
    }
    if (received > 0) {
        for (auto i = std::size_t(); i < descriptors.size(); ++i) {
            if (descriptors[i].revents & POLLIN) {
                const auto result = exit_status(processes[i], ExitWait::Block);
                return Exit {
                    .index = static_cast<std::int32_t>(i),
                    .status = result.status,
                    .code = result.code
                };
            }
        }
    }
    return {};
}
#elif defined(__APPLE__)
// NOTE_EXIT may precede waitpid readiness. Reap the notified child directly.
auto wait_for_exit_event(std::span<const Handle> processes) noexcept -> std::optional<Exit> {
    const auto queue = ::kqueue();
    if (queue < 0) {
        return {};
    }
    auto changes = std::vector<struct kevent>(processes.size());
    for (std::size_t i = 0; i < processes.size(); ++i) {
        EV_SET(
            &changes[i],
            processes[i].state->pid,
            EVFILT_PROC,
            EV_ADD | EV_ONESHOT,
            NOTE_EXIT,
            0,
            nullptr
        );
    }
    struct kevent event {};
    int received;
    do {
        received =
            ::kevent(queue, changes.data(), static_cast<int>(changes.size()), &event, 1, nullptr);
    } while (received < 0 && errno == EINTR);
    ::close(queue);
    if (received != 1 || ((event.flags & EV_ERROR) && event.data != ESRCH)) {
        return {};
    }
    // ESRCH on registration identifies a child that exited after our first scan.
    const auto child = std::ranges::find_if(processes, [&](const Handle& handle) {
        return static_cast<std::uintptr_t>(handle.state->pid) == event.ident;
    });
    if (child == processes.end()) {
        return {};
    }
    const auto result = exit_status(*child, ExitWait::Block);
    return Exit {
        .index = static_cast<std::int32_t>(child - processes.begin()),
        .status = result.status,
        .code = result.code
    };
}
#endif

} // namespace

auto wait_any(std::span<const Handle> processes) noexcept -> Exit {
    if (processes.empty() || processes.size() > static_cast<std::size_t>(INT_MAX)) {
        return {.index = 0, .status = 0, .code = EINVAL};
    }
    for (const auto& process : processes) {
        if (!process.state || process.state->waiting) {
            return {.index = 0, .status = 0, .code = process.state ? EBUSY : EBADF};
        }
    }

    struct Waiting final {
        std::span<const Handle> handles;

        ~Waiting() noexcept {
            for (const auto& handle : handles) {
                handle.state->waiting = false;
            }
        }
    };

    const auto waiting = Waiting {.handles = processes};

    for (const auto& process : processes) {
        process.state->waiting = true;
    }
    const auto mode = processes.size() == 1 ? ExitWait::Block : ExitWait::Poll;
    for (;;) {
        for (auto index = std::size_t(); index < processes.size(); ++index) {
            const auto result = exit_status(processes[index], mode);
            if (result.code || result.done) {
                return {
                    .index = static_cast<std::int32_t>(index),
                    .status = result.status,
                    .code = result.code
                };
            }
        }
#if defined(__APPLE__) || defined(__linux__)
        if (const auto completed = wait_for_exit_event(processes)) {
            return *completed;
        }
#endif
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}

namespace {

auto run_impl(
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view directory,
    std::string_view output,
    std::string_view error,
    std::span<std::string> variables
) noexcept -> RunResult {
    std::cout.flush();
    std::cerr.flush();
    auto child = spawn_impl(program, arguments, directory, true, output, error, variables);
    if (child.code != 0) {
        return {.status = 0, .code = child.code};
    }
    const auto completed = wait_any(std::span(&child.process, 1));
    return {.status = completed.status, .code = completed.code};
}

auto keep_child(const Group& group, Spawned child) noexcept -> std::int32_t {
    if (child.code == 0) {
        group.children->push_back(std::move(child.process));
    }
    return child.code;
}

} // namespace

auto run_redirected(
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view directory,
    std::string_view output,
    std::string_view error
) noexcept -> RunResult {
    return run_impl(program, arguments, directory, output, error, {});
}

auto run_with_variable(
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view name,
    std::string_view value
) noexcept -> RunResult {
    if (name.empty()
        || name.find('=') != std::string_view::npos
        || name.find('\0') != std::string_view::npos
        || value.find('\0') != std::string_view::npos) {
        return {.status = 0, .code = EINVAL};
    }
    auto variable = std::string(name);
    variable.push_back('=');
    variable.append(value);
    return run_impl(program, arguments, {}, {}, {}, std::span(&variable, 1));
}

auto group_new() noexcept -> Group {
    return {.children = std::make_shared<std::vector<Handle>>()};
}

auto group_spawn(
    const Group& group,
    std::string_view program,
    runtime::Slice<runtime::String> arguments
) noexcept -> std::int32_t {
    return group_spawn_to(group, program, arguments, {});
}

auto group_spawn_to(
    const Group& group,
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view output
) noexcept -> std::int32_t {
    if (!group.children) {
        return EBADF;
    }
    return keep_child(group, spawn_impl(program, arguments, {}, true, output));
}

auto group_spawn_with(
    const Group& group,
    std::string_view program,
    runtime::Slice<runtime::String> arguments,
    std::string_view directory,
    std::string_view output,
    std::string_view error,
    runtime::Slice<runtime::String> variables
) noexcept -> std::int32_t {
    if (!group.children) {
        return EBADF;
    }
    auto entries = std::vector<std::string>();
    entries.reserve(variables.size());
    for (const auto& variable : variables) {
        const auto entry = variable.as_str();
        const auto equals = entry.find('=');
        if (equals == 0 || equals == std::string_view::npos
            || entry.find('\0') != std::string_view::npos) {
            return EINVAL;
        }
        const auto prefix = entry.substr(0, equals + 1);
        // Preserve the order of overrides for the case-insensitive Windows table.
        std::erase_if(entries, [prefix](const auto& prior) noexcept {
            return std::string_view(prior).starts_with(prefix);
        });
        entries.emplace_back(entry);
    }
    if (output.empty()) {
        std::cout.flush();
    }
    if (error.empty()) {
        std::cerr.flush();
    }
    return keep_child(
        group, spawn_impl(program, arguments, directory, true, output, error, entries)
    );
}

auto group_wait_status(const Group& group) noexcept -> GroupResult {
    if (!group.children) {
        return {EBADF, {0, {0, {}}}};
    }
    const auto result = wait_any(*group.children);
    if (result.code == 0) {
        group.children->erase(group.children->begin() + result.index);
    }
    return {result.code, {result.index, {result.status, {}}}};
}

namespace {

enum class Kind { Read, Write, Wait };

struct Result final {
    runtime::Vector<std::uint8_t> bytes;
    std::int32_t code;
    std::int32_t status;
    bool end;
};

class Request final : public async::EventSource {
    using Completion = async::Completion<Result>;
    Handle process;
    Kind kind;
    runtime::Vector<std::uint8_t> bytes;
#if !defined(_WIN32)
    std::size_t offset = 0;
#endif
    bool active = false;
    bool attached = false;
    async::ResumeContinuation continuation;
    std::optional<Completion> completion;
#if defined(_WIN32)
    runtime::io::detail::WriteWorker writer;
#endif

    auto busy() noexcept -> bool&;
    auto attempt() noexcept -> std::optional<Completion>;
    auto suspend() noexcept -> bool;

    auto finish(std::int32_t code, bool end, std::int32_t status) noexcept -> Completion;

public:
    Request(Handle process, Kind kind, runtime::Vector<std::uint8_t> bytes) noexcept;
    ~Request() noexcept override;

    auto await_ready() const noexcept -> bool;

    template<typename Promise>
    auto await_suspend(std::coroutine_handle<Promise> handle) noexcept -> bool {
        continuation.bind(handle);
        return suspend();
    }

    auto await_resume() noexcept -> Completion;
    auto poll(async::Driver& driver) noexcept -> void override;
    auto wait(std::optional<std::int64_t> deadline) noexcept -> bool override;
};

auto Request::suspend() noexcept -> bool {
    if (continuation.cancel_requested()) {
        completion.emplace(Completion::cancelled());
        return false;
    }
    if (!process.state) {
        completion.emplace(finish(EBADF, false, 0));
        return false;
    }
    if (busy()) {
        completion.emplace(finish(EBUSY, false, 0));
        return false;
    }
    busy() = true;
    active = true;
    auto ready = attempt();
    if (ready) {
        completion.emplace(std::move(*ready));
        return false;
    }
    continuation.driver().attach(*this);
    attached = true;
    return true;
}

auto Request::await_ready() const noexcept -> bool {
    return false;
}

auto Request::await_resume() noexcept -> Completion {
    return std::move(*completion);
}

Request::Request(Handle process, Kind kind, runtime::Vector<std::uint8_t> bytes) noexcept
    : process(std::move(process)),
      kind(kind),
      bytes(std::move(bytes)) {}

Request::~Request() noexcept {
    if (attached) {
        continuation.driver().detach(*this);
    }
#if defined(_WIN32)
    writer.close();
#endif
    if (active) {
        busy() = false;
    }
}

auto Request::busy() noexcept -> bool& {
    if (kind == Kind::Read) {
        return process.state->reading;
    }
    if (kind == Kind::Write) {
        return process.state->writing;
    }
    return process.state->waiting;
}

auto Request::finish(std::int32_t code, bool end, std::int32_t status) noexcept -> Completion {
    return Completion::success_from([&]() noexcept {
        return Result {.bytes = std::move(bytes), .code = code, .status = status, .end = end};
    });
}

auto Request::attempt() noexcept -> std::optional<Completion> {
    if (kind == Kind::Wait) {
        const auto result = exit_status(process, ExitWait::Poll);
        if (result.code || result.done) {
            return finish(result.code, false, result.status);
        }
        return std::nullopt;
    }
#if defined(_WIN32)
    const auto& state = *process.state;
    if (kind == Kind::Write) {
        if (state.input_closed || !state.input) {
            return finish(EBADF, false, 0);
        }
        if (bytes.empty()) {
            return finish(0, false, 0);
        }
        if (!writer.started()) {
            const auto code = writer.start(state.input, std::span(bytes.begin(), bytes.size()));
            if (code != 0) {
                return finish(code, false, 0);
            }
        }
        if (!writer.ready()) {
            return std::nullopt;
        }
        return finish(writer.result(), false, 0);
    }
    if (!state.output) {
        return finish(EBADF, false, 0);
    }
    auto available = DWORD();
    if (!PeekNamedPipe(state.output, nullptr, 0, nullptr, &available, nullptr)) {
        const auto code = GetLastError();
        return finish(
            code == ERROR_BROKEN_PIPE ? 0 : static_cast<std::int32_t>(code),
            code == ERROR_BROKEN_PIPE,
            0
        );
    }
    if (available == 0) {
        return std::nullopt;
    }
    auto count = DWORD();
    if (!ReadFile(
            state.output,
            const_cast<std::uint8_t*>(bytes.begin()),
            std::min(available, static_cast<DWORD>(bytes.size())),
            &count,
            nullptr
        )) {
        const auto code = GetLastError();
        return finish(
            code == ERROR_BROKEN_PIPE ? 0 : static_cast<std::int32_t>(code),
            code == ERROR_BROKEN_PIPE,
            0
        );
    }
    bytes = runtime::Vector<std::uint8_t>::from_slice(
        runtime::Slice<std::uint8_t>(bytes.begin(), static_cast<std::size_t>(count))
    );
    return finish(0, count == 0, 0);
#else
    const auto& state = *process.state;
    if (kind == Kind::Write && offset == bytes.size()) {
        return finish(0, false, 0);
    }
    for (;;) {
#if defined(MSG_NOSIGNAL)
        constexpr auto flags = MSG_NOSIGNAL;
#else
        constexpr auto flags = 0;
#endif
        const auto count = kind == Kind::Read
            ? ::recv(state.socket, const_cast<std::uint8_t*>(bytes.begin()), bytes.size(), 0)
            : ::send(state.socket, bytes.begin() + offset, bytes.size() - offset, flags);
        if (count >= 0) {
            if (kind == Kind::Read) {
                auto received = runtime::Vector<std::uint8_t>::from_slice(
                    runtime::Slice<std::uint8_t>(bytes.begin(), static_cast<std::size_t>(count))
                );
                bytes = std::move(received);
                return finish(0, count == 0, 0);
            }
            if (count == 0) {
                return finish(EIO, false, 0);
            }
            offset += static_cast<std::size_t>(count);
            if (offset == bytes.size()) {
                return finish(0, false, 0);
            }
            continue;
        }
        if (errno == EINTR) {
            continue;
        }
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return std::nullopt;
        }
        return finish(errno, false, 0);
    }
#endif
}

auto Request::poll(async::Driver& driver) noexcept -> void {
    if (completion) {
        return;
    }
#if defined(_WIN32)
    if (continuation.cancel_requested() && writer.started()) {
        writer.cancel();
        if (!writer.ready()) {
            return;
        }
    }
#endif
    auto ready =
        continuation.cancel_requested() ? std::optional(Completion::cancelled()) : attempt();
    if (ready) {
        completion.emplace(std::move(*ready));
        continuation.enqueue(driver);
    }
}

auto Request::wait(std::optional<std::int64_t> deadline) noexcept -> bool {
    if (completion) {
        return false;
    }
#if !defined(_WIN32)
    auto timeout = async::detail::steady_poll_timeout(deadline);
    if (kind == Kind::Wait) {
#if defined(__linux__)
        const auto fd = exit_descriptor(process.state->pid);
        if (fd >= 0) {
            auto descriptor = pollfd {.fd = fd, .events = POLLIN, .revents = 0};
            const auto ready = ::poll(&descriptor, 1, timeout);
            ::close(fd);
            if (ready == 0 || (ready > 0 && (descriptor.revents & POLLIN))) {
                return true;
            }
        }
#endif
        // Bound exit observation latency when no event source is available.
        if (timeout < 0 || timeout > 10) {
            timeout = 10;
        }
        ::poll(nullptr, 0, timeout);
    } else {
        auto descriptor = pollfd {
            .fd = process.state->socket,
            .events = static_cast<short>(kind == Kind::Read ? POLLIN : POLLOUT),
            .revents = 0
        };
        if (::poll(&descriptor, 1, timeout) < 0 && errno != EINTR) {
            completion.emplace(finish(errno, false, 0));
            continuation.enqueue(continuation.driver());
        }
    }
#else
    const auto timeout = async::detail::steady_poll_timeout(deadline);
    if (kind == Kind::Wait) {
        WaitForSingleObject(
            process.state->process,
            timeout < 0 ? INFINITE : static_cast<DWORD>(timeout)
        );
    } else if (kind == Kind::Write) {
        writer.wait(timeout < 0 ? INFINITE : static_cast<DWORD>(timeout));
    } else {
        // Anonymous pipe reads have no readiness event. Peek before each read
        // and bound the polling interval without consuming data on cancellation.
        Sleep(timeout < 0 ? 10 : static_cast<DWORD>(std::min(timeout, 10)));
    }
#endif
    return true;
}

} // namespace

auto read(Handle process, std::size_t limit) noexcept -> async::AsyncOperation<ReadResult> {
    using Completion = async::Completion<ReadResult>;
    auto bytes = runtime::Vector<std::uint8_t>();
    for (auto i = std::size_t(0); i < std::min(limit, std::size_t(65536)); ++i) {
        bytes.push(0);
    }
    auto completed = co_await Request(std::move(process), Kind::Read, std::move(bytes));
    if (completed.is_cancelled()) {
        co_return Completion::cancelled();
    }
    if (completed.is_stopped()) {
        co_return Completion::stopped();
    }
    auto* result = completed.success_if();
    async::detail::require_protocol(result != nullptr);
    co_return Completion::success_from([&]() noexcept -> ReadResult {
        auto& value = result->value;
        // EOF or an error can still hold the request's original scratch buffer.
        auto output = value.code == 0 && !value.end ? std::move(value.bytes)
                                                    : runtime::Vector<std::uint8_t>();
        return {value.code, {value.end, {std::move(output), {}}}};
    });
}

auto write(Handle process, runtime::Vector<std::uint8_t> bytes) noexcept
    -> async::AsyncOperation<std::int32_t> {
    using Completion = async::Completion<std::int32_t>;
    auto completed = co_await Request(std::move(process), Kind::Write, std::move(bytes));
    if (completed.is_cancelled()) {
        co_return Completion::cancelled();
    }
    if (completed.is_stopped()) {
        co_return Completion::stopped();
    }
    const auto* result = completed.success_if();
    async::detail::require_protocol(result != nullptr);
    co_return Completion::success_from([&]() noexcept { return result->value.code; });
}

auto wait(Handle process) noexcept -> async::AsyncOperation<WaitResult> {
    using Completion = async::Completion<WaitResult>;
    auto completed = co_await Request(std::move(process), Kind::Wait, {});
    if (completed.is_cancelled()) {
        co_return Completion::cancelled();
    }
    if (completed.is_stopped()) {
        co_return Completion::stopped();
    }
    const auto* result = completed.success_if();
    async::detail::require_protocol(result != nullptr);
    co_return Completion::success_from([&]() noexcept -> WaitResult {
        return {result->value.code, {result->value.status, {}}};
    });
}

auto close_input(const Handle& process) noexcept -> std::int32_t {
    if (!process.state) {
        return EBADF;
    }
    auto& state = *process.state;
    if (state.input_closed) {
        return 0;
    }
    if (state.writing) {
        return EBUSY;
    }
#if defined(_WIN32)
    if (!state.input) {
        return EBADF;
    }
    if (!CloseHandle(state.input)) {
        return static_cast<std::int32_t>(GetLastError());
    }
    state.input = nullptr;
#else
    if (::shutdown(state.socket, SHUT_WR) != 0) {
        const auto code = errno;
        // The child may close its endpoint immediately after its final reply.
        // EOF is already satisfied then; do not turn a successful exit into failure.
        if (code != ENOTCONN) {
            return code;
        }
    }
#endif
    state.input_closed = true;
    return 0;
}

auto terminate(const Handle& process) noexcept -> std::int32_t {
#if defined(_WIN32)
    if (!process.state) {
        return EBADF;
    }
    const auto completed = exit_status(process, ExitWait::Poll);
    if (completed.code || completed.done) {
        return completed.code;
    }
    if (TerminateProcess(process.state->process, 1)) {
        return 0;
    }
    const auto code = GetLastError();
    // The process may have exited between the nonblocking observation and kill.
    return exit_status(process, ExitWait::Poll).done ? 0 : static_cast<std::int32_t>(code);
#else
    if (!process.state) {
        return EBADF;
    }
    if (process.state->status) {
        return 0;
    }
    return ::kill(process.state->pid, SIGKILL) == 0 ? 0 : errno;
#endif
}

} // namespace carven::standard::process
