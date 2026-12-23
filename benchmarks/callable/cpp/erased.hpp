#pragma once

#include <carven/runtime/call/callable.hpp>

#include <cstdint>

using Word = std::uint64_t;
using Result = carven::runtime::Outcome<Word>;
using Callback = carven::runtime::FunctionRef<Result(Word) noexcept>;

auto erased(Callback callback, Word count, Word seed) noexcept -> Result;
