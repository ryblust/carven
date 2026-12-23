#include <carven/hosting/api.hpp>
#include <carven/api/website/wasm/entry.hpp>
#include "browser.hpp"
#include <array>
#include <fstream>
#include <sstream>
#include <iostream>
#include <charconv>
#include <algorithm>
#include <format>
#include <print>
#include <utility>
#include <sys/stat.h>

namespace browser {

using carven::runtime::String;

static auto path(std::string_view name) -> std::string {
    std::string p(name);
    std::replace(p.begin(), p.end(), '.', '/');
    p += ".cv";
    if (!p.starts_with("crafts/") && std::ifstream("src/" + p)) {
        return "src/" + p;
    }
    return p;
}

auto exists(std::string_view name) noexcept -> bool {
    return bool(std::ifstream(path(name)));
}

auto read(std::string_view name) noexcept -> String {
    std::ifstream input(path(name));
    std::string data((std::istreambuf_iterator<char>(input)), {});
    return String::from_str(data);
}

auto write(std::string_view name, std::string_view text) noexcept -> bool {
    if (name.empty() || name.starts_with("/") || name.find("..") != std::string_view::npos) {
        return false;
    }
    std::string p = "generated/" + std::string(name);
    for (auto pos = 10uz; (pos = p.find('/', pos)) != std::string::npos; ++pos) {
        mkdir(p.substr(0, pos).c_str(), 0755);
    }
    std::ofstream f(p);
    f << text;
    f.close();
    return bool(f);
}

auto origin(std::string_view name) noexcept -> String {
    return String::from_str(path(name));
}

}

namespace {

auto read_source(void*, std::string_view module) noexcept -> std::expected<HostSource, HostError> {
    auto path = browser::path(module);
    auto file = std::ifstream(path);
    if (!file) {
        return std::unexpected(hosting_error(HostErrorKind::Input, "cannot read " + path));
    }
    return HostSource {
        .module_path = std::string(module),
        .origin = path,
        .text = std::string(std::istreambuf_iterator<char>(file), {})
    };
}

auto quoted(std::ostream& output, std::string_view text) noexcept -> void {
    output << '"';
    for (const auto byte : text) {
        switch (byte) {
            case '"':  output << "\\\""; break;
            case '\\': output << "\\\\"; break;
            case '\n': output << "\\n"; break;
            case '\r': output << "\\r"; break;
            case '\t': output << "\\t"; break;
            default:
                if (static_cast<unsigned char>(byte) < 32) {
                    output << std::format("\\u{:04x}", static_cast<unsigned char>(byte));
                } else {
                    output << byte;
                }
        }
    }
    output << '"';
}

auto json(std::ostream& output, const HostValue& value) noexcept -> bool {
    return std::visit(
        [&]<typename T>(const T& item) noexcept -> bool {
            if constexpr (std::same_as<T, std::monostate>) {
                output << "null";
            } else if constexpr (std::same_as<T, bool>) {
                output << (item ? "true" : "false");
            } else if constexpr (std::integral<T>) {
                // Keep 64-bit integers exact across the JavaScript boundary.
                if constexpr (sizeof(T) == 8) {
                    quoted(output, std::to_string(item));
                } else {
                    output << +item;
                }
            } else if constexpr (std::same_as<T, std::string>) {
                quoted(output, item);
            } else if constexpr (std::same_as<T, std::vector<HostValue>>) {
                output << '[';
                auto separator = "";
                for (const auto& child : item) {
                    output << std::exchange(separator, ",");
                    if (!json(output, child)) {
                        return false;
                    }
                }
                output << ']';
            } else if constexpr (std::same_as<T, HostRecord>) {
                output << '{';
                auto separator = "";
                for (const auto& field : item.fields) {
                    output << std::exchange(separator, ",");
                    quoted(output, field.name);
                    output << ':';
                    if (!json(output, field.value)) {
                        return false;
                    }
                }
                output << '}';
            } else {
                return false;
            }
            return true;
        },
        value
    );
}

auto report(const HostError& error) noexcept -> int {
    if (error.location) {
        std::println(
            std::cerr,
            "{}:{}:{}: {}",
            error.location->file,
            error.location->line,
            error.location->column,
            error.message
        );
    } else {
        std::println(std::cerr, "{}", error.message);
    }
    return 1;
}

} // namespace

namespace {

std::optional<HostSession> session;

auto dependencies() noexcept -> HostSourceResolver {
    return {
        .context = nullptr,
        .resolve = [](void*, std::string_view name) noexcept
            -> std::expected<std::optional<HostSource>, HostError> {
            auto source = read_source(nullptr, name);
            if (!source) {
                return std::unexpected(source.error());
            }
            return std::move(*source);
        }
    };
}

auto module_name(std::string path) noexcept -> std::string {
    if (path.starts_with("src/")) {
        path.erase(0, 4);
    }
    if (!path.ends_with(".cv") || path.size() <= 3) {
        return {};
    }
    path.resize(path.size() - 3uz);
    std::ranges::replace(path, '/', '.');
    return path;
}

auto update(std::span<const std::string> args) noexcept -> int {
    if (args.size() < 2uz) {
        return 2;
    }
    const auto module = module_name(args[0]);
    const auto sink = HostOutput {
        .context = nullptr,
        .write = [](void*, bool error, std::string_view bytes) noexcept {
            std::print(error ? std::cerr : std::cout, "{}", bytes);
        }
    };
    auto sources = std::vector<HostSource>();
    for (const auto& path : args.subspan(2uz)) {
        auto source = read_source(nullptr, module_name(path));
        if (!source) {
            return report(source.error());
        }
        sources.push_back(std::move(*source));
    }
    if (!session) {
        auto options = host_session_options();
        options.calls.output = sink;
        options.calls.limits.steps = 100000uz;
        auto created = HostSession::create(module, options);
        if (!created) {
            return report(created.error());
        }
        session.emplace(std::move(*created));
    }
    // Check this exact candidate once, and publish only if the requested entry is visible.
    const auto required = std::array<std::string_view, 1> {args[1]};
    const auto reloaded = session->reload(sources, dependencies(), required);
    if (!reloaded) {
        return report(reloaded.error());
    }
    return 0;
}

} // namespace

auto close_browser_host() noexcept -> void {
    if (session) {
        session->close();
    }
    session.reset();
}

auto run_browser_host(std::span<const std::string> args) noexcept -> int {
    if (args.empty()) {
        return 2;
    }
    if (args[0] == "update") {
        return update(args.subspan(1uz));
    }
    if (args[0] != "call" || args.size() < 2uz || !session) {
        return 2;
    }
    auto arguments = std::vector<HostValue>();
    for (const auto& text : args.subspan(2uz)) {
        auto value = std::int32_t();
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (error != std::errc() || end != text.data() + text.size()) {
            return 2;
        }
        arguments.emplace_back(value);
    }
    auto task = session->submit(args[1], arguments);
    if (!task) {
        return report(task.error());
    }
    while (!task->result() && session->poll(256uz) == HostSessionStatus::Runnable) {
    }
    const auto* result = task->result();
    if (!result) {
        task->cancel();
        std::println(std::cerr, "The preview has no provider for this pending operation.");
        return 1;
    }
    if (!*result) {
        return report(result->error());
    }
    const auto* value = std::get_if<HostValue>(&**result);
    if (!value) {
        if (const auto* failure = std::get_if<HostFailure>(&**result)) {
            std::println(std::cerr, "{}::{}", failure->module_path(), failure->name());
        } else {
            std::println(std::cerr, "The hosted call was cancelled.");
        }
        return 1;
    }
    auto output = std::ostringstream();
    if (!json(output, *value)) {
        std::println(std::cerr, "This preview cannot display the returned native value or enum.");
        return 1;
    }
    auto file = std::ofstream("generated/host-result.json");
    file << output.str();
    file.close();
    return file ? 0 : 1;
}

extern "C" int carven_execute() {
    using carven::runtime::String;
    std::ifstream f(".playground-command");
    std::vector<std::string> args;
    for (std::string line; std::getline(f, line, '\0');) {
        args.push_back(std::move(line));
    }
    if (args.size() < 2) {
        return 2;
    }
    int result = 1;
    if (args.front() == "host") {
        result = run_browser_host(std::span(args).subspan(1));
    } else {
        carven::runtime::Vector<String> extra;
        for (auto& a : std::span(args).subspan(2)) {
            extra.push(String::from_str(args[0] == "test" ? module_name(a) : a));
        }
        auto run = carven::api::website::wasm::entry::dispatch(
            String::from_str(args.front()),
            String::from_str(module_name(args[1])),
            extra
        );
        if (auto* ok = run.success_if()) {
            result = ok->value;
        }
    }
    std::cout.flush();
    std::cerr.flush();
    std::fflush(nullptr);
    return result;
}

extern "C" void carven_close() {
    close_browser_host();
}
