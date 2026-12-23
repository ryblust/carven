#include "native.hpp"
namespace {
struct Entry {
    Entry() noexcept { probe::mark(4); }
} entry;
}
