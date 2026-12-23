#include "arguments.hpp"
#include "json.hpp"

#include <fstream>
#include <iterator>
#include <string>

auto main(int argc, char** argv) -> int {
    if (argc != 3) {
        return 2;
    }
    const auto name = std::string_view(argv[1]);
    const auto verify = name == "verify";
    std::ifstream input(verify ? argv[2] : "json/events_32.json", std::ios::binary);
    if (!input) {
        return 2;
    }
    std::string text{std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
    if (verify) {
        std::printf("%llu\n", static_cast<unsigned long long>(products::validate(text)));
        return 0;
    }
    auto operation = products::validate;
    if (name == "events_32_trailing") {
        text.push_back('#');
    } else if (name == "events_32_dom") {
        operation = products::record_fields;
    } else if (name == "events_32_tree") {
        operation = products::record_text_bytes;
    } else if (name != "events_32_valid") {
        return 2;
    }
    const auto count = products::count(argv[2]);
    std::uint64_t checksum = 0;
    const auto start = products::Clock::now();
    for (std::uint64_t index = 0; index < count; ++index) {
        checksum += operation(text);
    }
    products::report(start, count, checksum);
}
