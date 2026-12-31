#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

namespace NSaturate {
/**
 * Convert a float to int16_t, pinning out of range values to the int16_t limits
 * @param[in] value Value to convert. Fractions are truncated toward zero
 * @return Converted value, or 0 if the input is NaN
 */
inline int16_t ToInt16(float value) {
    if (std::isnan(value)) {
        return 0;
    }

    static constexpr float min = std::numeric_limits<int16_t>::min();
    static constexpr float max = std::numeric_limits<int16_t>::max();
    return static_cast<int16_t>(std::clamp(value, min, max));
}
} // namespace NSaturate
