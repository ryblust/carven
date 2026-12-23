#include "clock_guard.hpp"

// A successful include leaves a trace. A negative lookup need not. Let
// the ordinary, full-search compilation handle units that can observe one.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wbuiltin-macro-redefined"
#undef __has_include
#undef __has_include_next
#undef __has_embed
#pragma clang diagnostic pop
#pragma GCC poison __has_include __has_include_next __has_embed
