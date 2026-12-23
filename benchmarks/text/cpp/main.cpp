#include "arguments.hpp"
#include "kernel.hpp"

namespace {

constexpr std::string_view scope = "carven::modules::semantic_product_archive_preparation";
constexpr std::string_view spelling = "::carven::modules::semantic_product_archive_preparation::SomeType";

template<typename Work>
auto execute(bool verify, std::uint64_t count, Work work) -> int {
    if (verify) {
        const auto result = work();
        std::fwrite(result.data(), 1, result.size(), stdout);
        std::putchar('\n');
        return 0;
    }
    std::uint64_t checksum = 0;
    const auto start = products::Clock::now();
    for (std::uint64_t i = 0; i < count; ++i) {
        checksum += work().size();
    }
    products::report(start, count, checksum);
    return 0;
}

auto search_input(std::string_view name) -> std::string {
    const auto pattern = text_workload::search_pattern;
    if (name == "text_find_short") {
        return std::string("let x = ").append(pattern).append(";\n");
    }
    const std::string_view unit = name == "text_find_sparse" ? "x" : "runtime::trace::<Stryng> ";
    const auto prefix = 65536 - pattern.size();
    std::string text;
    text.reserve(65536);
    for (std::size_t i = 0; i < prefix / unit.size(); ++i) {
        text.append(unit);
    }
    text.append(unit.substr(0, prefix % unit.size()));
    if (name != "text_find_missing") {
        text.append(pattern);
    }
    return text;
}

} // namespace

auto main(int argc, char** argv) -> int {
    if (argc != 3) {
        return 2;
    }
    const auto verify = std::string_view(argv[1]) == "verify";
    const auto name = std::string_view(argv[verify ? 2 : 1]);
    const auto count = verify ? 0 : products::count(argv[2]);
    if (name == "text_find_short" || name == "text_find_sparse"
        || name == "text_find_dense" || name == "text_find_missing") {
        const auto text = search_input(name);
        if (verify) {
            std::printf("%llu\n", static_cast<unsigned long long>(text_workload::search(text)));
            return 0;
        }
        std::uint64_t checksum = 0;
        const auto start = products::Clock::now();
        for (std::uint64_t i = 0; i < count; ++i) {
            checksum += text_workload::search(text);
        }
        products::report(start, count, checksum);
        return 0;
    }
    if (name == "text_short") {
        return execute(verify, count, [] { return text_workload::short_text("x"); });
    }
    if (name == "text_short_pair") {
        return execute(verify, count, [] { return text_workload::short_pair("a", "b"); });
    }
    if (name == "text_qualified") {
        const std::string identifier = "IdentifierLongerThanSmallStringStorage";
        return execute(verify, count, [&] { return text_workload::qualified(scope, identifier); });
    }
    if (name == "text_descriptor") {
        return execute(verify, count, [] { return text_workload::descriptor("Read", spelling); });
    }
    return 2;
}
