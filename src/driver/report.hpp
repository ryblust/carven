#pragma once

#include <cstdio>
#include <string_view>

#if defined(_WIN32)
#include <fcntl.h>
#include <io.h>
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace carven::driver::report {

// The command owns stdout until process exit. Native static calls and their
// children can write to descriptor 1 without passing through CapturedOutput.
inline auto reserve_output() noexcept -> int {
    if (std::fflush(stdout) != 0) return -1;
#if defined(_WIN32)
    const int saved = ::_dup(::_fileno(stdout));
    if (saved < 0) return -1;
    const auto handle = reinterpret_cast<HANDLE>(::_get_osfhandle(saved));
    if (!::SetHandleInformation(handle, HANDLE_FLAG_INHERIT, 0)
        || ::_dup2(::_fileno(stderr), ::_fileno(stdout)) != 0
        || !::SetStdHandle(STD_OUTPUT_HANDLE, reinterpret_cast<HANDLE>(::_get_osfhandle(::_fileno(stdout))))) {
        ::_close(saved);
        return -1;
    }
#else
    const int saved = ::fcntl(STDOUT_FILENO, F_DUPFD_CLOEXEC, 3);
    if (saved < 0) return -1;
    if (::dup2(STDERR_FILENO, STDOUT_FILENO) < 0) {
        ::close(saved);
        return -1;
    }
#endif
    return saved;
}

inline auto restore_output(int saved) noexcept -> bool {
    const bool flushed = std::fflush(stdout) == 0;
#if defined(_WIN32)
    const bool restored = ::_dup2(saved, ::_fileno(stdout)) == 0
        && ::SetStdHandle(STD_OUTPUT_HANDLE, reinterpret_cast<HANDLE>(::_get_osfhandle(::_fileno(stdout))));
    ::_close(saved);
#else
    const bool restored = ::dup2(saved, STDOUT_FILENO) >= 0;
    ::close(saved);
#endif
    return flushed && restored;
}

inline auto publish(int saved, std::string_view json) noexcept -> bool {
#if defined(_WIN32)
    auto* stream = ::_fdopen(saved, "wb");
#else
    auto* stream = ::fdopen(saved, "w");
#endif
    if (!stream) {
#if defined(_WIN32)
        ::_close(saved);
#else
        ::close(saved);
#endif
        return false;
    }
    const bool wrote = std::fwrite(json.data(), 1, json.size(), stream) == json.size()
        && std::fputc('\n', stream) != EOF;
    return std::fclose(stream) == 0 && wrote;
}

} // namespace carven::driver::report
