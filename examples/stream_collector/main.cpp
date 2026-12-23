#include <carven/api/stream_collector/workflow.hpp>

#include <iostream>
#include <sstream>

namespace {

namespace workflow = carven::api::stream_collector::workflow;

auto collect_demo(const char* second) {
    auto first_input = std::istringstream("alpha\nbeta\nalpha\ngamma\n");
    auto second_input = std::istringstream(second);
    return workflow::collect(first_input, second_input);
}

auto show(const workflow::Report& report) -> void {
    std::cout << "Read " << report.total << " records; unique: " << report.records.size()
              << "; duplicates: " << report.duplicates << '\n';
    for (const auto& record : report.records) {
        std::cout << record.as_str() << '\n';
    }
}

} // namespace

auto main(int argc, char** argv) -> int {
    if (argc > 2) {
        std::cerr << "Usage: stream-collector [second-input]\n";
        return 1;
    }
    // Both streams have already been destroyed when we inspect the result.
    const auto result = collect_demo(argc == 2 ? argv[1] : "beta\ndelta\ngamma\ndelta\n");
    if (result.is_stopped()) {
        std::cerr << "Stream collection stopped.\n";
        return 1;
    }
    if (const auto* error = result.failure_if<workflow::RecordTooLong>()) {
        std::cerr << "Record too long: " << error->bytes << " bytes (limit " << error->limit
                  << ")\n";
        return 1;
    }
    if (const auto* success = result.success_if()) {
        show(success->value);
        return 0;
    }
    std::cerr << "Unhandled stream collection failure.\n";
    return 1;
}
