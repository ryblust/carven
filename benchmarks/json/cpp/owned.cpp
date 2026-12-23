// Benchmark-only parser for an independently owning JSON tree.
#include "memory.hpp"

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace {

using std::size_t;
using Clock = std::chrono::steady_clock;
using Bytes = std::string_view;

[[noreturn]] auto fail(Bytes message) -> void {
    std::fwrite(message.data(), 1, message.size(), stderr);
    std::fputc('\n', stderr);
    std::exit(EXIT_FAILURE);
}

struct Number {
    std::string lexeme;
};

struct Member;

struct Value {
    using Array = std::vector<Value>;
    using Object = std::vector<Member>;

    Value();
    Value(Value&&) noexcept;
    Value& operator=(Value&&) noexcept;
    ~Value();

    auto find(Bytes key) const -> const Value*;

    std::variant<std::monostate, bool, Number, std::string, Array, Object> data;
};

struct Member {
    std::string name;
    Value value;
};

Value::Value() = default;
Value::Value(Value&&) noexcept = default;
Value& Value::operator=(Value&&) noexcept = default;
Value::~Value() = default;

auto Value::find(Bytes key) const -> const Value* {
    const auto* object = std::get_if<Object>(&data);
    if (object) {
        for (auto it = object->rbegin(); it != object->rend(); ++it) {
            if (it->name == key) {
                return &it->value;
            }
        }
    }
    return nullptr;
}

struct Failure {
    const char* kind;
    size_t offset;
    std::optional<size_t> sequence_start;

    auto message() const -> std::string {
        if (sequence_start) {
            return std::string("UTF8 ") + kind + " " + std::to_string(offset)
                + " " + std::to_string(*sequence_start);
        }
        return std::string("JSON ") + kind + " " + std::to_string(offset);
    }
};

auto check_utf8(Bytes text) -> std::optional<Failure> {
    size_t offset = 0;
    while (offset < text.size()) {
        const size_t start = offset;
        const auto lead = static_cast<unsigned char>(text[offset++]);
        if (lead < 0x80) {
            continue;
        }
        size_t remaining;
        if (lead >= 0xc2 && lead <= 0xdf) {
            remaining = 1;
        } else if (lead >= 0xe0 && lead <= 0xef) {
            remaining = 2;
        } else if (lead >= 0xf0 && lead <= 0xf4) {
            remaining = 3;
        } else {
            return Failure{"InvalidLead", start, start};
        }
        for (; remaining != 0; --remaining, ++offset) {
            if (offset == text.size()) {
                return Failure{"Truncated", offset, start};
            }
            const auto current = static_cast<unsigned char>(text[offset]);
            if (current < 0x80 || current >= 0xc0) {
                return Failure{"InvalidContinuation", offset, start};
            }
            if (offset != start + 1) {
                continue;
            }
            if ((lead == 0xe0 && current < 0xa0) || (lead == 0xf0 && current < 0x90)) {
                return Failure{"Overlong", offset, start};
            }
            if (lead == 0xed && current >= 0xa0) {
                return Failure{"Surrogate", offset, start};
            }
            if (lead == 0xf4 && current >= 0x90) {
                return Failure{"TooLarge", offset, start};
            }
        }
    }
    return std::nullopt;
}

auto append_scalar(std::string& output, uint32_t value) -> void {
    const auto continuation = [&](unsigned shift) {
        output.push_back(static_cast<char>(0x80 | ((value >> shift) & 0x3f)));
    };
    if (value < 0x80) {
        output.push_back(static_cast<char>(value));
        return;
    }
    if (value < 0x800) {
        output.push_back(static_cast<char>(0xc0 | (value >> 6)));
    } else if (value < 0x10000) {
        output.push_back(static_cast<char>(0xe0 | (value >> 12)));
        continuation(6);
    } else {
        output.push_back(static_cast<char>(0xf0 | (value >> 18)));
        continuation(12);
        continuation(6);
    }
    continuation(0);
}

enum class Mode { Scan, Decode, Build };

template<Mode mode>
class Parser {
public:
    explicit Parser(Bytes text) : text_(text) {}

    auto document(Value* output = nullptr) -> bool {
        return ingress() && value(output, 0) && complete(true);
    }

    auto standalone_string(std::string& output) -> bool {
        return ingress() && expect('"') && string(&output) && complete(false);
    }

    auto decoded_bytes() const -> size_t {
        return decoded_bytes_;
    }

    auto error() const -> Failure {
        return *error_;
    }

private:
    static constexpr bool build = mode == Mode::Build;

    auto ingress() -> bool {
        error_ = check_utf8(text_);
        return !error_;
    }

    auto reject(const char* kind, size_t offset) -> bool {
        error_ = Failure{kind, offset, std::nullopt};
        return false;
    }

    auto peek() const -> char {
        return offset_ < text_.size() ? text_[offset_] : '\0';
    }

    auto next_is(char expected) -> bool {
        if (peek() != expected) {
            return false;
        }
        ++offset_;
        return true;
    }

    auto unexpected() -> bool {
        return reject(offset_ == text_.size() ? "UnexpectedEnd" : "UnexpectedByte", offset_);
    }

    auto expect(char expected) -> bool {
        return next_is(expected) || unexpected();
    }

    auto spaces() -> void {
        while (const auto byte = peek()) {
            if (byte != ' ' && byte != '\t' && byte != '\n' && byte != '\r') {
                return;
            }
            ++offset_;
        }
    }

    auto complete(bool trailing_space) -> bool {
        if (trailing_space) {
            spaces();
        }
        return offset_ == text_.size() || reject("TrailingInput", offset_);
    }

    auto literal(Bytes expected) -> bool {
        for (const auto byte : expected) {
            if (!expect(byte)) {
                return false;
            }
        }
        return true;
    }

    static auto digit(char byte) -> bool {
        return byte >= '0' && byte <= '9';
    }

    auto digits() -> bool {
        const auto start = offset_;
        while (digit(peek())) {
            ++offset_;
        }
        return start != offset_ || reject("InvalidNumber", offset_);
    }

    auto number(Value* output) -> bool {
        const auto start = offset_;
        next_is('-');
        if (next_is('0')) {
            if (digit(peek())) {
                return reject("InvalidNumber", offset_);
            }
        } else if (!digits()) {
            return false;
        }
        if (next_is('.') && !digits()) {
            return false;
        }
        if (next_is('e') || next_is('E')) {
            if (!next_is('+')) {
                next_is('-');
            }
            if (!digits()) {
                return false;
            }
        }
        if constexpr (build) {
            output->data.template emplace<Number>(std::string(text_.substr(start, offset_ - start)));
        }
        return true;
    }

    auto hex(uint32_t& scalar) -> bool {
        scalar = 0;
        for (int digit_index = 0; digit_index < 4; ++digit_index) {
            if (offset_ == text_.size()) {
                return reject("UnexpectedEnd", offset_);
            }
            const auto byte = peek();
            uint32_t value;
            if (byte >= '0' && byte <= '9') {
                value = byte - '0';
            } else if (byte >= 'a' && byte <= 'f') {
                value = byte - 'a' + 10;
            } else if (byte >= 'A' && byte <= 'F') {
                value = byte - 'A' + 10;
            } else {
                return reject("InvalidHex", offset_);
            }
            ++offset_;
            scalar = (scalar << 4) | value;
        }
        return true;
    }

    auto unicode(uint32_t& scalar) -> bool {
        const auto start = offset_ - 2;
        if (!hex(scalar)) {
            return false;
        }
        if (scalar < 0xd800 || scalar > 0xdfff) {
            return true;
        }
        if (scalar >= 0xdc00 || !next_is('\\') || !next_is('u')) {
            return reject("UnpairedSurrogate", start);
        }
        const auto second = offset_ - 2;
        uint32_t low;
        if (!hex(low)) {
            return false;
        }
        if (low < 0xdc00 || low > 0xdfff) {
            return reject("UnpairedSurrogate", second);
        }
        scalar = 0x10000 + ((scalar - 0xd800) << 10) + low - 0xdc00;
        return true;
    }

    auto string(std::string* output) -> bool {
        while (true) {
            const auto start = offset_;
            while (offset_ < text_.size()) {
                const auto byte = static_cast<unsigned char>(text_[offset_]);
                if (byte < 0x20 || byte == '"' || byte == '\\') {
                    break;
                }
                ++offset_;
            }
            if (offset_ == text_.size()) {
                return reject("UnexpectedEnd", offset_);
            }
            const auto stop = static_cast<unsigned char>(text_[offset_]);
            if (stop < 0x20) {
                return reject("ControlCharacter", offset_);
            }
            if constexpr (mode != Mode::Scan) {
                output->append(text_.substr(start, offset_ - start));
            }
            ++offset_;
            if (stop == '"') {
                return true;
            }
            if (offset_ == text_.size()) {
                return reject("UnexpectedEnd", offset_);
            }
            const auto code = text_[offset_++];
            char decoded;
            switch (code) {
                case '"': case '/': case '\\': decoded = code; break;
                case 'b': decoded = '\b'; break;
                case 'f': decoded = '\f'; break;
                case 'n': decoded = '\n'; break;
                case 'r': decoded = '\r'; break;
                case 't': decoded = '\t'; break;
                case 'u': {
                    uint32_t scalar;
                    if (!unicode(scalar)) {
                        return false;
                    }
                    if constexpr (mode != Mode::Scan) {
                        append_scalar(*output, scalar);
                    }
                    continue;
                }
                default: return reject("InvalidEscape", offset_ - 1);
            }
            if constexpr (mode != Mode::Scan) {
                output->push_back(decoded);
            }
        }
    }

    auto text() -> bool {
        if constexpr (mode == Mode::Scan) {
            return string(nullptr);
        } else {
            std::string decoded;
            if (!string(&decoded)) {
                return false;
            }
            decoded_bytes_ += decoded.size();
            return true;
        }
    }

    auto member(Value::Object* members, size_t depth) -> bool {
        if (!expect('"')) {
            return false;
        }
        Value* child = nullptr;
        if constexpr (build) {
            std::string key;
            if (!string(&key)) {
                return false;
            }
            spaces();
            if (!expect(':')) {
                return false;
            }
            spaces();
            if (offset_ == text_.size()) {
                return unexpected();
            }
            members->emplace_back(Member{std::move(key), Value{}});
            child = &members->back().value;
        } else {
            if (!text()) {
                return false;
            }
            spaces();
            if (!expect(':')) {
                return false;
            }
        }
        return value(child, depth);
    }

    template<bool object>
    auto container(Value* output, size_t depth) -> bool {
        using Container = std::conditional_t<object, Value::Object, Value::Array>;
        constexpr char close = object ? '}' : ']';
        if (depth == 64) {
            return reject("DepthLimit", offset_);
        }
        ++offset_;
        Container* children = nullptr;
        if constexpr (build) {
            children = &output->data.template emplace<Container>();
        }
        spaces();
        if (next_is(close)) {
            return true;
        }
        do {
            if constexpr (object) {
                if (!member(children, depth + 1)) {
                    return false;
                }
            } else {
                Value* child = nullptr;
                if constexpr (build) {
                    spaces();
                    if (offset_ == text_.size()) {
                        return unexpected();
                    }
                    child = &children->emplace_back();
                }
                if (!value(child, depth + 1)) {
                    return false;
                }
            }
            spaces();
            if (next_is(close)) {
                return true;
            }
            if (!expect(',')) {
                return false;
            }
            spaces();
        } while (true);
    }

    auto value(Value* output, size_t depth) -> bool {
        spaces();
        switch (peek()) {
            case '{': return container<true>(output, depth);
            case '[': return container<false>(output, depth);
            case '"':
                ++offset_;
                if constexpr (build) {
                    return string(&output->data.template emplace<std::string>());
                } else {
                    return text();
                }
            case 't':
            case 'f': {
                const auto boolean = peek() == 't';
                if (!literal(boolean ? "true" : "false")) {
                    return false;
                }
                if constexpr (build) {
                    output->data.template emplace<bool>(boolean);
                }
                return true;
            }
            case 'n': return literal("null");
            default:
                if (peek() == '-' || digit(peek())) {
                    return number(output);
                }
                return unexpected();
        }
    }

    Bytes text_;
    size_t offset_ = 0;
    size_t decoded_bytes_ = 0;
    std::optional<Failure> error_;
};

auto quote(Bytes value, std::string& output) -> void {
    constexpr char hex[] = "0123456789abcdef";
    output.push_back('"');
    for (const auto raw : value) {
        switch (const auto byte = static_cast<unsigned char>(raw)) {
            case '"': output.append("\\\""); break;
            case '\\': output.append("\\\\"); break;
            case '\b': output.append("\\b"); break;
            case '\f': output.append("\\f"); break;
            case '\n': output.append("\\n"); break;
            case '\r': output.append("\\r"); break;
            case '\t': output.append("\\t"); break;
            default:
                if (byte < 0x20) {
                    output.append("\\u00");
                    output.push_back(hex[byte >> 4]);
                    output.push_back(hex[byte & 0xf]);
                } else {
                    output.push_back(raw);
                }
        }
    }
    output.push_back('"');
}

auto serialize(const Value& value, std::string& output) -> void {
    std::visit([&]<typename Node>(const Node& node) {
        if constexpr (std::is_same_v<Node, std::monostate>) {
            output.append("null");
        } else if constexpr (std::is_same_v<Node, bool>) {
            output.append(node ? "true" : "false");
        } else if constexpr (std::is_same_v<Node, Number>) {
            output.append(node.lexeme);
        } else if constexpr (std::is_same_v<Node, std::string>) {
            quote(node, output);
        } else {
            constexpr bool object = std::is_same_v<Node, Value::Object>;
            output.push_back(object ? '{' : '[');
            bool first = true;
            for (const auto& item : node) {
                if (!std::exchange(first, false)) {
                    output.push_back(',');
                }
                if constexpr (object) {
                    quote(item.name, output);
                    output.push_back(':');
                    serialize(item.value, output);
                } else {
                    serialize(item, output);
                }
            }
            output.push_back(object ? '}' : ']');
        }
    }, value.data);
}

auto check_storage() -> void {
    constexpr Bytes source = R"({"duplicate":[1.02001234567890123456789E+999],"an independently owned field name":"independently owned text beyond SSO","dupli\u0063ate":-0})";
    Value value;
    {
        std::string input(source);
        if (!Parser<Mode::Build>(input).document(&value)) {
            fail("ownership probe failed to parse");
        }
        std::fill(input.begin(), input.end(), 'x');
    }
    std::string canonical;
    serialize(value, canonical);
    constexpr Bytes expected = R"({"duplicate":[1.02001234567890123456789E+999],"an independently owned field name":"independently owned text beyond SSO","duplicate":-0})";
    const auto* last = value.find("duplicate");
    const auto* number = last ? std::get_if<Number>(&last->data) : nullptr;
    if (canonical != expected || !number || number->lexeme != "-0") {
        fail("ownership, number spelling or duplicate lookup mismatch");
    }
}

auto contract(Bytes frames) -> void {
    check_storage();
    while (!frames.empty()) {
        if (frames.size() < 3) {
            fail("incomplete corpus frame");
        }
        const auto byte = [&](size_t index) { return static_cast<unsigned char>(frames[index]); };
        const size_t length = byte(0) | (byte(1) << 8) | (byte(2) << 16);
        frames.remove_prefix(3);
        if (length > frames.size()) {
            fail("oversized corpus frame");
        }
        const auto input = frames.substr(0, length);
        frames.remove_prefix(length);
        Parser<Mode::Scan> scan(input);
        const auto validation = scan.document() ? "ok" : scan.error().message();
        Parser<Mode::Build> parse(input);
        Value value;
        std::string canonical;
        if (parse.document(&value)) {
            serialize(value, canonical);
        } else {
            canonical = parse.error().message();
        }
        std::string decoded = "-";
        if (!input.empty() && input.front() == '"') {
            Parser<Mode::Decode> decode(input);
            std::string text;
            if (decode.standalone_string(text)) {
                decoded.clear();
                quote(text, decoded);
            } else {
                decoded = decode.error().message();
            }
        }
        std::cout << validation << " | " << canonical << " | " << decoded << '\n';
    }
}

auto elapsed(Clock::time_point start) -> int64_t {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - start).count();
}

auto parse_object(Bytes text, Value& value) -> bool {
    Parser<Mode::Build> parser(text);
    if (!parser.document(&value)) {
        fail(parser.error().message());
    }
    return std::holds_alternative<Value::Object>(value.data);
}

auto rejected(Bytes text) -> size_t {
    Parser<Mode::Build> parser(text);
    Value partial;
    if (parser.document(&partial)) {
        fail("truncated workload was accepted");
    }
    const auto failure = parser.error();
    if (Bytes(failure.kind) != "UnexpectedEnd" || failure.offset != text.size() || failure.sequence_start) {
        fail(failure.message());
    }
    return 1;
}

template<Mode mode>
auto fresh(Bytes text, size_t count, bool failure = false) -> void {
    size_t checksum = 0;
    json_probe::begin();
    const auto start = Clock::now();
    for (size_t iteration = 0; iteration < count; ++iteration) {
        if constexpr (mode == Mode::Build) {
            if (failure) {
                checksum += rejected(text);
            } else {
                Value value;
                checksum += parse_object(text, value);
            }
        } else {
            Parser<mode> parser(text);
            if (!parser.document()) {
                if constexpr (mode == Mode::Scan) {
                    if (failure) continue;
                }
                fail(parser.error().message());
            }
            if constexpr (mode == Mode::Scan) {
                ++checksum;
            } else {
                checksum += parser.decoded_bytes();
            }
        }
    }
    const auto time = elapsed(start);
    json_probe::end();
    json_probe::show();
    std::cout << count << ' ' << time << ' ' << checksum << '\n';
}

auto tree_bytes(const Value& value) -> std::uint64_t {
    return std::visit([]<typename Node>(const Node& node) -> std::uint64_t {
        if constexpr (std::is_same_v<Node, Number>) {
            return 1 + node.lexeme.size();
        } else if constexpr (std::is_same_v<Node, std::string>) {
            return 1 + node.size();
        } else if constexpr (std::is_same_v<Node, Value::Array>) {
            std::uint64_t total = 1;
            for (const auto& item : node) total += tree_bytes(item);
            return total;
        } else if constexpr (std::is_same_v<Node, Value::Object>) {
            std::uint64_t total = 1;
            for (const auto& item : node) total += item.name.size() + tree_bytes(item.value);
            return total;
        } else {
            return 1;
        }
    }, value.data);
}

auto selected(Bytes text, Bytes key) -> std::uint64_t {
    Value document;
    parse_object(text, document);
    const auto* records = document.find("records");
    const auto* array = records ? std::get_if<Value::Array>(&records->data) : nullptr;
    if (!array || array->empty()) return 0;
    const auto* field = array->front().find(key);
    if (!field) return 0;
    const auto* string = std::get_if<std::string>(&field->data);
    const auto* number = std::get_if<Number>(&field->data);
    if (!string && !number) fail("selected field is not a string or number");
    const Bytes bytes = string ? *string : number->lexeme;
    std::uint64_t hash = 0xcbf29ce484222325ULL;
    for (const auto byte : bytes) hash = (hash ^ static_cast<unsigned char>(byte)) * 0x100000001b3ULL;
    return hash;
}

auto retained(Bytes text, size_t count, size_t batch, Bytes mode) -> void {
    if (batch == 0 || count % batch != 0) {
        fail("invalid batch");
    }
    std::vector<Value> documents;
    documents.reserve(batch);
    size_t checksum = 0;
    int64_t time = 0;
    for (size_t iteration = 0; iteration < count; iteration += batch) {
        if (mode == "build") {
            json_probe::begin();
        }
        const auto start = Clock::now();
        for (size_t item = 0; item < batch; ++item) {
            Value document;
            const auto object = parse_object(text, document);
            if (mode != "walk") checksum += object;
            documents.push_back(std::move(document));
        }
        if (mode == "build") {
            time += elapsed(start);
            json_probe::end();
        } else {
            json_probe::begin();
        }
        if (mode == "walk") {
            const auto traversal = Clock::now();
            for (const auto& document : documents) checksum += tree_bytes(document);
            time += elapsed(traversal);
            json_probe::end();
        }
        const auto release = Clock::now();
        documents.clear();
        if (mode == "drop") {
            time += elapsed(release);
            json_probe::end();
        }
    }
    json_probe::show();
    std::cout << count << ' ' << time << ' ' << checksum << '\n';
}

auto size_arg(Bytes text) -> size_t {
    size_t number;
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), number);
    if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size() || number == 0) {
        fail("expected positive count or batch");
    }
    return number;
}

auto read_file(const char* name) -> std::string {
    std::ifstream file(name, std::ios::binary);
    if (!file) {
        fail(std::string("cannot open ") + name);
    }
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

} // namespace

int main(int argc, char** argv) {
    const Bytes mode = argc > 1 ? argv[1] : "";
    if (argc == 2 && mode == "layout") {
        std::cout << sizeof(Value) << ' ' << sizeof(Member) << ' ' << sizeof(std::string) << '\n';
    } else if (argc == 3 && mode == "contract") {
        contract(read_file(argv[2]));
    } else if (argc == 6 && mode == "pick") {
        const auto count = size_arg(argv[2]);
        const auto input = read_file(argv[3]);
        std::uint64_t checksum = 0;
        const auto start = Clock::now();
        for (size_t index = 0; index < count; ++index) checksum += selected(input, argv[5]);
        const auto time = elapsed(start);
        std::cout << count << ' ' << time << ' ' << checksum << '\n';
    } else if (argc == 5) {
        const auto count = size_arg(argv[2]);
        const auto text = read_file(argv[3]);
        if (mode == "scan") {
            fresh<Mode::Scan>(text, count);
        } else if (mode == "strict") {
            fresh<Mode::Scan>(text, count, true);
        } else if (mode == "decode") {
            fresh<Mode::Decode>(text, count);
        } else if (mode == "parse") {
            fresh<Mode::Build>(text, count);
        } else if (mode == "reject") {
            fresh<Mode::Build>(text, count, true);
        } else if (mode == "build" || mode == "walk" || mode == "drop") {
            retained(text, count, size_arg(argv[4]), mode);
        } else {
            fail("unknown stage");
        }
    } else {
        fail("expected layout, contract FILE, or STAGE COUNT FILE BATCH");
    }
}
