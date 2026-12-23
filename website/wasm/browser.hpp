#pragma once
#include "src/evaluation/native/value.hpp"

namespace browser {

auto catalog() noexcept -> carven::evaluation::native::Catalog;
auto origin(std::string_view) noexcept -> carven::runtime::String;
auto read(std::string_view) noexcept -> carven::runtime::String;
auto exists(std::string_view) noexcept -> bool;
auto write(std::string_view, std::string_view) noexcept -> bool;

}
