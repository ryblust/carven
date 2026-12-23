#include "native.hpp"
int probe::branch() noexcept {
#if __has_include(<carven/test-entry.cpp>)
    return 7;
#else
    return 3;
#endif
}
