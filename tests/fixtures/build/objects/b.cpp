#include "native.hpp"
namespace {
struct Entry {
    Entry() noexcept { probe::mark(3); }
} entry;
}
int probe::keep_b() noexcept { return 2; }
