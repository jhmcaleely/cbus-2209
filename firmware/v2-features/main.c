#include <stdio.h>
#include "pico/stdlib.h"

#include "can_pico_2209.h"
#include "stepper.h"


int main()
{
    init_can_pico_2209();
    stdio_init_all();

    complete_init_stepper();
    assert_stepper_api();

    printf("Init complete\n");
    
    enable_motor();

    gpio_put(LED_PIN, 1) ;
    rotate(away);
    gpio_put(LED_PIN, 0) ;
    rotate(toward);

    disable_motor();


    uint32_t reg;
    if (read_register(GCONF, &reg)) {
        uint32_t gconf = reg & 0x3FF;
        uint32_t pdn_diable = (gconf & 0x40) >> 6;
        printf("GCONF %x, PDN_DISABLE %x\n", gconf, pdn_diable);

        if (accounted_write(GCONF, gconf | 0x40)) {
            printf("written GCONF\n");
        }
    }

    if (read_register(GCONF, &reg)) {
        uint32_t gconf = reg & 0x3FF;
        uint32_t pdn_diable = (gconf & 0x40) >> 6;
        printf("GCONF %x, PDN_DISABLE %x\n", gconf, pdn_diable);
    }

    if (accounted_write(TCOOLTHRS, 64)) {
        printf("TCOOLTHRS: 3200\n");
    }


    while (true) {
        // prove comms continue to work each loop.
        assert_stepper_api();

        enable_motor();

        gpio_put(LED_PIN, 1) ;
        dance();

        disable_motor();
        gpio_put(LED_PIN, 0) ;


        sleep_ms(1000);
    }
}
