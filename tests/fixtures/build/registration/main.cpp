#include <filesystem>
#include <fstream>
#include <iostream>
#include <string_view>

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "fail") {
        std::cout << "failure: reached\n";
        return 7;
    }
    if (argc != 5
        || !std::filesystem::is_regular_file(argv[1])
        || std::filesystem::path(argv[1]).stem() != "selected-tool"
        || !std::filesystem::is_regular_file(argv[2])
        || !std::filesystem::is_regular_file(argv[3])
        || std::filesystem::path(argv[3]).stem() != "exit"
        || std::string_view(argv[4]) != "literal") {
        return 6;
    }
    std::ifstream archive(argv[2], std::ios::binary);
    char signature[8];
    if (!archive.read(signature, sizeof signature)
        || std::string_view(signature, sizeof signature) != "!<arch>\n") {
        return 6;
    }
    std::cout << "main: passed\n";
}
