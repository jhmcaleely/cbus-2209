#include "can_pico_2209.h"
#include "stepper.h"
#include "hardware/gpio.h"
#include "hardware/clocks.h"

void init_gpio_output(uint pin, bool value) {
    gpio_init(pin);
    gpio_set_dir(pin, GPIO_OUT);
    gpio_put(pin, value);
}

void init_can_pico_2209(void) {
    // Power off CAN transciever (avoids transients on bus)
    init_gpio_output(TRANSCIEVER_SLNT_GPIO, true);

    // Power off the motor driver
    init_gpio_output(ENABLE_GPIO, false);

    // Initialize the Pico onboard LED
    init_gpio_output(LED_GPIO, false);

    // clock speed to suit CAN PIO
    set_sys_clock_khz(SYSTEM_CLOCK_RATE, true);
}