#pragma once

namespace native_probe {
int value() noexcept;
int initializations() noexcept;
bool physical_location() noexcept;
const char* source_file() noexcept;
}
