#include <carven/std/fs/path.hpp>

#include <cassert>
#include <string_view>

auto main() -> int {
    namespace contract = carven::providers::crafts::carven::std::fs::path;
    static_assert(contract::join::source_name == "join");
    static_assert(contract::join::binding_name == "carven::standard::fs::join");
    auto saw_parent = false;
    auto saw_filename = false;
    auto saw_join = false;
    contract::visit_native_bindings([&]<auto Operation>(std::string_view name) {
        if constexpr (requires { Operation("folder/file.cv"); }) {
            if (name == contract::parent::binding_name) {
                assert(Operation("folder/file.cv").as_str() == "folder");
                saw_parent = true;
            } else {
                assert(name == contract::filename::binding_name);
                assert(Operation("folder/file.cv").as_str() == "file.cv");
                saw_filename = true;
            }
        } else {
            assert(name == contract::join::binding_name);
            assert(Operation("folder", "file.cv").as_str() == "folder/file.cv");
            saw_join = true;
        }
    });
    assert(saw_parent && saw_filename && saw_join);
}
