#include "browser.hpp"
#include "src/evaluation/native/binding.hpp"
#include <carven/std/providers/bindings.hpp>

namespace browser {

auto catalog() noexcept -> carven::evaluation::native::Catalog {
    using namespace carven;
    evaluation::native::CatalogBuilder b;
#define OPERATION(symbol, effects)                                                                 \
    b.operation<&standard::symbol>("carven::standard::" #symbol, effects, true)
    OPERATION(channel::create, false);
    OPERATION(channel::close, false);
    OPERATION(channel::try_send, false);
    OPERATION(channel::try_receive, false);
    OPERATION(channel::send, false);
    OPERATION(channel::receive, false);
    OPERATION(channel::Result::available, false);
    OPERATION(channel::Result::end, false);
    OPERATION(channel::take_bytes, false);
    OPERATION(fs::open, true);
    OPERATION(fs::read, true);
    OPERATION(fs::size, true);
    OPERATION(fs::close, true);
    OPERATION(fs::write_bytes, true);
    OPERATION(fs::status, true);
    OPERATION(fs::create_directories, true);
    OPERATION(fs::canonical, true);
    OPERATION(fs::resolve, true);
    OPERATION(fs::remove, true);
    OPERATION(fs::files, true);
    OPERATION(fs::OpenResult::code, false);
    OPERATION(fs::OpenResult::take_reader, false);
    OPERATION(fs::ReadResult::code, false);
    OPERATION(fs::StatusResult::code, false);
    OPERATION(fs::StatusResult::kind, false);
    OPERATION(fs::RemovalResult::code, false);
    OPERATION(fs::RemovalResult::removed, false);
    OPERATION(fs::PathResult::code, false);
    OPERATION(fs::PathsResult::code, false);
    OPERATION(fs::ReadResult::take_bytes, false);
    OPERATION(fs::PathResult::take_path, false);
    OPERATION(fs::PathsResult::take_paths, false);
    OPERATION(io::write_stdout, true);
    OPERATION(io::write_output, true);

#undef OPERATION
    b.conversion<standard::fs::Reader, standard::fs::Reader>("carven::standard::fs::Reader");
    b.conversion<standard::channel::Handle, standard::channel::Handle>(
        "carven::standard::channel::Handle"
    );
    b.conversion<standard::channel::Result, standard::channel::Result>(
        "carven::standard::channel::Result"
    );
    b.conversion<bool, bool>({});
    b.conversion<std::uint8_t, std::uint8_t>({});
    b.conversion<std::int32_t, std::int32_t>({});
    b.conversion<std::uint64_t, std::uint64_t>({});
    b.conversion<runtime::String, runtime::String>({});
    b.conversion<runtime::Vector<std::uint8_t>, runtime::Vector<std::uint8_t>>({});
    b.conversion<runtime::Vector<runtime::String>, runtime::Vector<runtime::String>>({});
    b.conversion<std::int32_t, std::size_t>({});
    b.conversion<std::size_t, std::size_t>({});
    return std::move(b).finish();
}

}
