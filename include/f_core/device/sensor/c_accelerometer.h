#pragma once

#include "c_sensor_device.h"

#include <array>

class CAccelerometer : public CSensorDevice {
  public:
    /**
     * Constructor
     * @param[in] dev Zephyr Device Structure
     */
    explicit CAccelerometer(const device& dev);

    /**
     * See parent docs
     */
    bool UpdateSensorValue();

    /**
     * See parent docs
     */
    sensor_value GetSensorValue(sensor_channel chan) const override;

  private:
    using CBase = CSensorDevice;

    std::array<sensor_value, 3> acceleration{};
};
