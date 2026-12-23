#include "native.hpp"
extern "C" int fixture_aliased_value() noexcept { return 9; }
extern "C" int fixture_alias() noexcept asm("_fixture_aliased_value");
int probe::alias_value() noexcept { return fixture_alias(); }
