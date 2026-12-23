#pragma once

#include <carven/runtime/parallel/map.hpp>

#include <utility>

namespace carven::compiler {

template<class Work>
auto join(Work first, Work second) noexcept {
    auto run = [second](unsigned) noexcept { return second(); };
    runtime::parallel::Queue<unsigned, decltype(run), false> queue(run, 2, 1);
    queue.send(0, 0);
    auto left = first();
    auto right = queue.receive();
    return left.is_stopped() ? std::move(left) : std::move(right);
}

}
