#include <carven/api/library.hpp>
#include <cstdio>

int main() {
    std::printf("%d\n", static_cast<int>(carven::api::library::answer()));
}
