#include "simdjson.h"
#include "yyjson.h"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace {

using Bytes = std::string_view;
using Clock = std::chrono::steady_clock;
using simdjson::ondemand::json_type;

[[noreturn]] void fail(Bytes reason) {
    std::cerr << reason << '\n';
    std::exit(EXIT_FAILURE);
}

std::string read(const char* path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) fail("cannot read JSON fixture");
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

size_t positive(Bytes text) {
    size_t value{};
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    if (value == 0 || result.ec != std::errc{} || result.ptr != text.end())
        fail("expected a positive iteration or batch count");
    return value;
}

std::uint64_t field_checksum(Bytes text) {
    std::uint64_t hash = 0xcbf29ce484222325ULL;
    for (const auto byte : text) hash = (hash ^ static_cast<unsigned char>(byte)) * 0x100000001b3ULL;
    return hash;
}

bool space(char ch) { return ch == ' ' || ch == '\n' || ch == '\r' || ch == '\t'; }

Bytes trim(Bytes text) {
    while (!text.empty() && space(text.front())) text.remove_prefix(1);
    while (!text.empty() && space(text.back())) text.remove_suffix(1);
    return text;
}

// Validate a numeric lexeme without imposing the range of a machine number.
bool number(Bytes text) {
    const auto digit = [](char ch) { return ch >= '0' && ch <= '9'; };
    size_t i = !text.empty() && text.front() == '-';
    const auto digits = [&] {
        const auto first = i;
        while (i < text.size() && digit(text[i])) ++i;
        return first != i;
    };
    if (i < text.size() && text[i] == '0') ++i;
    else if (!digits()) return false;
    if (i < text.size() && text[i] == '.') {
        ++i;
        if (!digits()) return false;
    }
    if (i < text.size() && (text[i] == 'e' || text[i] == 'E')) {
        ++i;
        if (i < text.size() && (text[i] == '+' || text[i] == '-')) ++i;
        if (!digits()) return false;
    }
    return i == text.size();
}

template <typename Node>
bool full_value(Node& node, json_type type, size_t depth);

bool nested(simdjson::ondemand::value& child, size_t depth) {
    json_type type{};
    return !child.type().get(type) && full_value(child, type, depth);
}

template <typename Node>
bool full_value(Node& node, json_type type, size_t depth) {
    switch (type) {
    case json_type::array: {
        simdjson::ondemand::array elements;
        if (depth == 64 || node.get_array().get(elements)) return false;
        for (auto value : elements) {
            simdjson::ondemand::value child;
            if (value.get(child) || !nested(child, depth + 1)) return false;
        }
        return true;
    }
    case json_type::object: {
        simdjson::ondemand::object object;
        if (depth == 64 || node.get_object().get(object)) return false;
        for (auto item : object) {
            Bytes key;
            simdjson::ondemand::value child;
            if (item.unescaped_key().get(key) || item.value().get(child)
                || !nested(child, depth + 1)) return false;
        }
        return true;
    }
    case json_type::string: {
        Bytes decoded;
        return !node.get_string().get(decoded);
    }
    case json_type::number:
        if constexpr (std::is_same_v<Node, simdjson::ondemand::value>) {
            return number(trim(node.raw_json_token()));
        } else {
            Bytes token;
            return !node.raw_json_token().get(token) && number(trim(token));
        }
    case json_type::boolean: {
        bool value{};
        return !node.get_bool().get(value);
    }
    case json_type::null: {
        bool value{};
        return !node.is_null().get(value) && value;
    }
    case json_type::unknown:
        return false;
    }
    return false;
}

bool strict(simdjson::ondemand::parser& parser, const simdjson::padded_string& input) {
    simdjson::ondemand::document doc;
    json_type type{};
    if (parser.iterate(input).get(doc) || doc.type().get(type)) return false;
    if (type == json_type::number) {
        Bytes token;
        return !doc.raw_json_token().get(token) && trim(token) == trim(Bytes(input))
            && number(trim(token));
    }
    return full_value(doc, type, 0) && doc.at_end();
}

std::uint64_t pick(simdjson::ondemand::parser& parser, const simdjson::padded_string& input,
                   Bytes key) {
    simdjson::ondemand::document doc;
    if (parser.iterate(input).get(doc)) fail("On-Demand input could not be indexed");
    simdjson::ondemand::array records;
    auto error = doc["records"].get_array().get(records);
    if (error == simdjson::NO_SUCH_FIELD) return 0;
    if (error) fail(simdjson::error_message(error));
    for (auto record : records) {
        simdjson::ondemand::value field;
        error = record[key].get(field);
        if (error == simdjson::NO_SUCH_FIELD) return 0;
        if (error) fail(simdjson::error_message(error));
        json_type type{};
        if (field.type().get(type)) fail("selected field has no type");
        if (type == json_type::number) {
            const auto lexeme = trim(field.raw_json_token());
            if (!number(lexeme)) fail("selected field has an invalid number");
            return field_checksum(lexeme);
        }
        Bytes decoded;
        if (field.get_string().get(decoded)) fail("selected field is not a string or number");
        return field_checksum(decoded);
    }
    return 0;
}

constexpr auto read_flags = YYJSON_READ_NUMBER_AS_RAW;
using Document = std::unique_ptr<yyjson_doc, decltype(&yyjson_doc_free)>;

Document load(Bytes text, const yyjson_alc* allocator = nullptr) {
    return Document(yyjson_read_opts(const_cast<char*>(text.data()), text.size(),
                                    read_flags, allocator, nullptr), yyjson_doc_free);
}

std::string serialize(yyjson_doc* doc) {
    size_t bytes = 0;
    const std::unique_ptr<char, decltype(&std::free)> data(yyjson_write(doc, 0, &bytes), std::free);
    if (!data) fail("yyjson could not serialize its owning tree");
    return {data.get(), bytes};
}

void ownership() {
    const Bytes expected = R"({"duplicate":[1.02001234567890123456789E+999],"an independently owned field name":"independently owned text beyond SSO","duplicate":-0})";
    Document doc(nullptr, yyjson_doc_free);
    {
        std::string input = R"({"duplicate":[1.02001234567890123456789E+999],"an independently owned field name":"independently owned text beyond SSO","dupli\u0063ate":-0})";
        doc = load(input);
        if (!doc) fail("yyjson ownership witness did not parse");
        std::fill(input.begin(), input.end(), 'x');
        if (serialize(doc.get()) != expected) fail("yyjson tree aliased the overwritten input");
    }
    if (serialize(doc.get()) != expected) fail("yyjson tree did not retain its own bytes");
    yyjson_val* last = nullptr;
    size_t index, size;
    yyjson_val* key;
    yyjson_val* value;
    yyjson_obj_foreach(yyjson_doc_get_root(doc.get()), index, size, key, value) {
        if (Bytes(yyjson_get_str(key), yyjson_get_len(key)) == "duplicate") last = value;
    }
    if (!last || !yyjson_is_raw(last) || Bytes(yyjson_get_raw(last), yyjson_get_len(last)) != "-0")
        fail("yyjson last-member traversal lost the lexeme");
}

std::uint64_t tree_bytes(yyjson_val* node) {
    if (yyjson_is_str(node) || yyjson_is_raw(node)) return 1 + yyjson_get_len(node);
    std::uint64_t total = 1;
    if (yyjson_is_arr(node)) {
        size_t index, size;
        yyjson_val* value;
        yyjson_arr_foreach(node, index, size, value) { total += tree_bytes(value); }
    } else if (yyjson_is_obj(node)) {
        size_t index, size;
        yyjson_val* key;
        yyjson_val* value;
        yyjson_obj_foreach(node, index, size, key, value) {
            total += yyjson_get_len(key) + tree_bytes(value);
        }
    }
    return total;
}

struct Allocations {
    std::map<size_t, size_t> sizes;
    size_t requests = 0;
    size_t releases = 0;
    size_t bytes = 0;
    bool active = false;

    void request(size_t size) {
        if (!active) return;
        ++requests;
        bytes += size;
        ++sizes[size];
    }

    void release() { releases += active; }

    yyjson_alc hooks() {
        return {
            [](void* ctx, size_t size) {
                static_cast<Allocations*>(ctx)->request(size);
                return std::malloc(size);
            },
            [](void* ctx, void* old, size_t, size_t size) {
                const bool had_allocation = old != nullptr;
                auto* next = std::realloc(old, size);
                if (next) {
                    auto& counts = *static_cast<Allocations*>(ctx);
                    counts.request(size);
                    if (had_allocation) counts.release();
                }
                return next;
            },
            [](void* ctx, void* value) {
                if (value) static_cast<Allocations*>(ctx)->release();
                std::free(value);
            },
            this,
        };
    }

    void print() const {
        std::cout << requests << ' ' << releases << ' ' << bytes;
        for (const auto& [size, count] : sizes) std::cout << ' ' << size << ':' << count;
        std::cout << '\n';
    }
};

std::int64_t elapsed(Clock::time_point start) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count();
}

void owning(Bytes text, Bytes stage, size_t count, size_t batch, bool instrument) {
    if (count % batch != 0) fail("iterations must form whole batches");
    std::vector<Document> documents;
    documents.reserve(batch);
    Allocations allocations;
    const auto hooks = allocations.hooks();
    const auto* allocator = instrument ? &hooks : nullptr;
    std::uint64_t checksum = 0;
    std::int64_t duration = 0;
    for (size_t iteration = 0; iteration < count; iteration += batch) {
        allocations.active = stage == "build";
        const auto start = Clock::now();
        for (size_t index = 0; index < batch; ++index) {
            auto doc = load(text, allocator);
            if (!doc) fail("yyjson rejected a timed owning-tree workload");
            if (stage != "walk") checksum += yyjson_is_obj(yyjson_doc_get_root(doc.get()));
            documents.push_back(std::move(doc));
        }
        if (stage == "build") duration += elapsed(start);
        allocations.active = stage != "build";
        if (stage == "walk") {
            const auto traversal = Clock::now();
            for (const auto& doc : documents) checksum += tree_bytes(yyjson_doc_get_root(doc.get()));
            duration += elapsed(traversal);
            allocations.active = false;
        }
        const auto drop = Clock::now();
        documents.clear();
        if (stage == "drop") duration += elapsed(drop);
        allocations.active = false;
    }
    if (instrument) allocations.print();
    std::cout << count << ' ' << duration << ' ' << checksum << '\n';
}

void contract(Bytes frames, bool owning_trees) {
    if (owning_trees) ownership();
    simdjson::ondemand::parser parser;
    while (!frames.empty()) {
        if (frames.size() < 3) fail("incomplete contract frame");
        const auto byte = [&](size_t index) { return static_cast<unsigned char>(frames[index]); };
        const size_t length = byte(0) | (byte(1) << 8) | (byte(2) << 16);
        frames.remove_prefix(3);
        if (length > frames.size()) fail("oversized contract frame");
        const auto input = frames.substr(0, length);
        frames.remove_prefix(length);
        if (owning_trees) {
            const auto doc = load(input);
            if (doc) std::cout << "ok | " << serialize(doc.get()) << '\n';
            else std::cout << "reject\n";
        } else {
            std::cout << strict(parser, simdjson::padded_string(input)) << '\n';
        }
    }
}

} // namespace

int main(int argc, char** argv) {
    const Bytes mode = argc > 1 ? argv[1] : "";
    if (argc == 2 && mode == "versions") {
        std::cout << SIMDJSON_VERSION << ' ' << yyjson_version()
                  << ' ' << simdjson::get_active_implementation()->name() << '\n';
    } else if (argc == 3 && (mode == "yyjson-contract" || mode == "simdjson-contract")) {
        contract(read(argv[2]), mode == "yyjson-contract");
    } else if ((mode == "scan" && argc == 5) || (mode == "pick" && argc == 6)) {
        const auto count = positive(argv[2]);
        const simdjson::padded_string input(read(argv[3]));
        simdjson::ondemand::parser parser;
        if (parser.allocate(input.size())) fail("simdjson allocation failed");
        std::uint64_t checksum = 0;
        const auto start = Clock::now();
        if (mode == "scan") {
            for (size_t i = 0; i < count; ++i) checksum += strict(parser, input);
        } else {
            for (size_t i = 0; i < count; ++i) checksum += pick(parser, input, argv[5]);
        }
        const auto time = elapsed(start);
        std::cout << count << ' ' << time << ' ' << checksum << '\n';
    } else if (argc == 5 || argc == 6) {
        if (mode != "build" && mode != "walk" && mode != "drop") fail("unknown library stage");
        if (argc == 6 && Bytes(argv[5]) != "allocations") fail("unknown owning-tree option");
        owning(read(argv[3]), mode, positive(argv[2]), positive(argv[4]), argc == 6);
    } else {
        fail("expected versions, a contract file, or STAGE COUNT INPUT BATCH [OPTION]");
    }
}
