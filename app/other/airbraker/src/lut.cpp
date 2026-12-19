#include "quantile_lut_data.h"
#include <cmath>
#include <cstdint>
#include <zephyr/kernel.h>
#include <algorithm>
namespace NModel {

static const float lower_bounds_lut[] = {LUT_LOWER_BOUNDS_INITIALIZER};
static const float upper_bounds_lut[] = {LUT_UPPER_BOUNDS_INITIALIZER};

struct IndexParts {
    std::size_t whole; // The index of the LUT value just before this value
    float fraction;    // How far between LUT[whole] and LUT[whole+1] we are for interpolating
};

/**
 * Linearly interpolate between from and to
 * @param amt value between 0 and 1 inclusive. How far between the two values
 * @returns linearly interpolated between from and to depending on amt
 *          if amt = 0, returns from
 *          if amt = 1, returns to
 * This does not do bounds checking (it extrapolates), it is your responsibility to not pass in
 * any value of amount outside of the suggested range (or be prepared to face the consequences)
 */
float lerp(float amount, float from, float to) { return (from * (1 - amount)) + (to * amount); }
static const float lut_pressure_values[AUTOGEN_ATMOSPHERE_LUT_LEN] = {AUTOGEN_ATMOSPHERE_LUT_Y};

IndexParts genAltitudeIndexParts(float value) {
    if (value < AUTOGEN_ATMOSPHERE_LUT_MIN_X) {
        return {0, 0};
    }
    if (value > AUTOGEN_ATMOSPHERE_LUT_MAX_X) {
        // to keep common code path below, if we would be at the point of last element and element off the end of the array
        // this will return second to last, 1 which causes the lerping to calculate the last element in its entirety
        return {AUTOGEN_ATMOSPHERE_LUT_LEN - 2, 1};
    }

    float float_index = (AUTOGEN_ATMOSPHERE_LUT_LEN - 1) * (value - AUTOGEN_ATMOSPHERE_LUT_MIN_X) / (AUTOGEN_ATMOSPHERE_LUT_MAX_X - AUTOGEN_ATMOSPHERE_LUT_MIN_X);

    float whole_part = 0;
    float fractional_part = modff(float_index, &whole_part);

    if (whole_part >= AUTOGEN_ATMOSPHERE_LUT_LEN - 1) {
        // to keep common code path below, if we would be at the point of last element and element off the end of the array
        // this will return second to last, 1 which causes the lerping to calculate the last element in its entirety
        return {AUTOGEN_ATMOSPHERE_LUT_LEN - 2, 1};
    }

    return {(std::size_t) whole_part, fractional_part};
}

void AltitudeLut(float pressure_pa, float *alt_out){
    IndexParts index = genAltitudeIndexParts(pressure_pa);
    float previous = lut_pressure_values[index.whole];
    float next = lut_pressure_values[index.whole + 1];
    *alt_out = lerp(index.fraction, previous, next);
    //printk("%f pa = %f m\n", pressure_pa, *alt_out);
}

IndexParts genIndexParts(float value) {
    if (value < LUT_MINIMUM_X) {
        return {0, 0};
    }
    if (value > LUT_MAXIMUM_X) {
        // to keep common code path below, if we would be at the point of last element and element off the end of the array
        // this will return second to last, 1 which causes the lerping to calculate the last element in its entirety
        return {LUT_SIZE - 2, 1};
    }

    float float_index = (LUT_SIZE - 1) * (value - LUT_MINIMUM_X) / (LUT_MAXIMUM_X - LUT_MINIMUM_X);

    float whole_part = 0;
    float fractional_part = modff(float_index, &whole_part);

    if (whole_part >= LUT_SIZE - 1) {
        // to keep common code path below, if we would be at the point of last element and element off the end of the array
        // this will return second to last, 1 which causes the lerping to calculate the last element in its entirety
        return {LUT_SIZE - 2, 1};
    }
    return {(std::size_t) whole_part, fractional_part};
}

/**
 * Find bounds in LUT based on altitude
 * @param[in] altitude_est estimated altitude
 * @param[out] lower the lower bound of the LUT at this altitude.
 * @param[out] upper the upper bound of the LUT at this altitude.
 */
void boundsLUT(float altitude_est, float *lower, float *upper) {
    IndexParts index = genIndexParts(altitude_est);
    float lowerPrevious = lower_bounds_lut[index.whole];
    float lowerNext = lower_bounds_lut[index.whole + 1];
    float upperPrevious = upper_bounds_lut[index.whole];
    float upperNext = upper_bounds_lut[index.whole + 1];
    *lower = lerp(index.fraction, lowerPrevious, lowerNext);
    *upper = lerp(index.fraction, upperPrevious, upperNext);
}
float CalculateQuantile(float altitude, float velocity) {
    float z_hat_min = 0;
    float z_hat_max = 0;
    boundsLUT(altitude, &z_hat_min, &z_hat_max);
    float q = (velocity - z_hat_min) / (z_hat_max - z_hat_min);
    if (q > 1) {
        return 1;
    } else if (q < 0) {
        return 0;
    }
    return q;
}
float CalcActuatorEffort(float altitude, float velocity, const float Kp){
    float quantile = CalculateQuantile(altitude, velocity);
    float error = quantile - 0.5F;
    float extension = std::clamp(quantile + (error * Kp), 0.0f, 1.0f);
    return extension;
}
} // namespace NModel
