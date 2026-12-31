#pragma once

#include "c_sensor_device.h"

#include <array>

class CGyroscope : public CSensorDevice {
  public:
    /**
     * Constructor
     * @param[in] dev Zephyr device structure
     */
    explicit CGyroscope(const device& dev);

    /**
     * See parent docs
     */
    bool UpdateSensorValue() override;

    /**
     * See parent docs
     */
    sensor_value GetSensorValue(sensor_channel chan) const override;

  private:
    /**
     * Destructor
     */
    using CBase = CSensorDevice;

    std::array<sensor_value, 3> gyroscopeData{};
};
