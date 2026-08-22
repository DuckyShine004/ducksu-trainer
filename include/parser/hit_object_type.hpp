#pragma once

#include <cstdint>

namespace parser {

enum class HitObjectType : std::uint8_t {
    Circle = 1 << 0,
    Slider = 1 << 1,
    NewCombo = 1 << 2,
    Spinner = 1 << 3,
    ColourHax = (1 << 4) | (1 << 5) | (1 << 6),
    Hold = 1 << 7
};

} // namespace parser
