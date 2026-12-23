#include <carven/api/main.hpp>

#include <fstream>

auto main(int argc, char** argv) -> int {
    if (argc < 2 || argc > 3 || !std::ifstream(argv[1], std::ios::binary)) return 2;
    carven::api::main::observe(argc == 3);
}
