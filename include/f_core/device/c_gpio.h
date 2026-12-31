#pragma once

#include <zephyr/drivers/gpio.h>

class CGpio {
  public:
    /**
     * Constructor
     * @param[in] gpioDev Zephyr GPIO spec. Copied, so temporaries are safe
     * @param[in] output bool, true if pin is for output. Outputs start inactive
     */
    explicit CGpio(const gpio_dt_spec& gpioDev, const bool output = true) : gpioDev(gpioDev) {
        gpio_pin_configure_dt(&this->gpioDev, output ? GPIO_OUTPUT_INACTIVE : GPIO_INPUT);
    }

    /**
     * Gets the logical level of the pin
     * @return 1 if active, 0 if inactive, -EIO if I/O error, -EWOULDBLOCK if operation would block
     */
    int GetPin() const;

    /**
     * Sets the logical level of the pin
     * @param value[in] level to set the pin to
     * @return 0 if successful, -EIO if I/O error, -EWOULDBLOCK if operation would block
     */
    int SetPin(int value);

    /**
     * Toggles the logical level of the pin
     * @return 0 if successful, -EIO if I/O error, -EWOULDBLOCK if operation would block
     */
    int TogglePin();

    const gpio_dt_spec* GetDev();

  private:
    const gpio_dt_spec gpioDev;
};
