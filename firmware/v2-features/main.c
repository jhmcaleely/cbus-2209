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

    sleep_ms(10);

    if (accounted_write(TCOOLTHRS, 0xfffff)) {
        printf("TCOOLTHRS: 0xfffff\n");
    }
    if (accounted_write(SGTHRS, 0x98)) {
        printf("SGTHRS: 0x98\n");
    }

    read_gconf();
    printf("Init complete\n");
    
    enable_motor();

    gpio_put(LED_GPIO, 1) ;
    rotate(away);
    gpio_put(LED_GPIO, 0) ;
    enable_motor();
    rotate(toward);

    disable_motor();

    printf("done!\n");

}
