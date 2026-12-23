#include <carven/std/fs/native.hpp>

#include <cassert>
#include <cerrno>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <string_view>

namespace {

auto write(const std::filesystem::path& path, std::string_view bytes) -> void {
    auto output = std::ofstream(path, std::ios::binary | std::ios::trunc);
    output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    output.close();
    assert(output);
}

auto read(const std::filesystem::path& path) -> std::string {
    auto input = std::ifstream(path, std::ios::binary);
    assert(input);
    return std::string(std::istreambuf_iterator<char>(input), {});
}

} // namespace

auto main(int argc, char** argv) -> int {
    assert(argc == 2);
    namespace fs = carven::standard::fs;
    const auto root = std::filesystem::path(argv[1]) / "native-files";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    const auto source = root / "source.bin";
    const auto destination = root / "destination.bin";
    auto bytes = std::string(131073, '\0');
    bytes.front() = '\xff';
    bytes.back() = '\x7f';
    write(source, bytes);

    auto copied = fs::copy_file_if_different(source.string(), destination.string());
    assert(copied.code == 0 && copied.copied);
    assert(read(destination) == bytes);
    const auto original = fs::signature(destination.string());
    assert(original.code == 0);
    write(source, bytes);
    copied = fs::copy_file_if_different(source.string(), destination.string());
    assert(copied.code == 0 && !copied.copied);
    assert(fs::signature(destination.string()).path.as_str() == original.path.as_str());

    // An equal-size change beyond the comparison buffer must replace the file.
    const auto modified = std::filesystem::last_write_time(source);
    bytes[65536] = '\x80';
    write(source, bytes);
    std::filesystem::last_write_time(source, modified);
    copied = fs::copy_file_if_different(source.string(), destination.string());
    assert(copied.code == 0 && copied.copied);
    assert(read(destination) == bytes);
    assert(fs::signature(destination.string()).path.as_str() != original.path.as_str());
    copied = fs::copy_file_if_different(source.string(), source.string());
    assert(copied.code == 0 && !copied.copied);

    write(source, {});
    copied = fs::copy_file_if_different(source.string(), destination.string());
    assert(copied.code == 0 && copied.copied);
    assert(read(destination).empty());
    copied = fs::copy_file_if_different(source.string(), destination.string());
    assert(copied.code == 0 && !copied.copied);

    const auto stable = fs::signature(destination.string());
    copied = fs::copy_file_if_different((root / "missing").string(), destination.string());
    assert(copied.code != 0 && !copied.copied);
    assert(fs::signature(destination.string()).path.as_str() == stable.path.as_str());
    copied = fs::copy_file_if_different(source.string(), (root / "absent/output").string());
    assert(copied.code != 0 && !copied.copied);
    copied = fs::copy_file_if_different(root.string(), destination.string());
    assert(copied.code != 0 && !copied.copied);
    copied = fs::copy_file_if_different(source.string(), root.string());
    assert(copied.code != 0 && !copied.copied);
    copied = fs::copy_file_if_different(std::string_view("bad\0path", 8), destination.string());
    assert(copied.code == EINVAL && !copied.copied);

#if !defined(_WIN32)
    const auto linked = root / "linked.bin";
    const auto target = root / "target.bin";
    write(source, "new content");
    write(target, "untouched target");
    std::filesystem::create_symlink(std::filesystem::absolute(target), linked);
    copied = fs::copy_file_if_different(source.string(), linked.string());
    assert(copied.code == 0 && copied.copied);
    assert(!std::filesystem::is_symlink(linked));
    assert(read(linked) == "new content");
    assert(read(target) == "untouched target");
#endif
}
