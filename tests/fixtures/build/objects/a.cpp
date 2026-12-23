#include "native.hpp"
namespace {
int log_number;
struct Mark {
    explicit Mark(int value) noexcept { probe::mark(value); }
};
Mark first(1);
Mark second(2);
}
void probe::mark(int value) noexcept { log_number = log_number * 10 + value; }
int probe::order() noexcept { return log_number; }
