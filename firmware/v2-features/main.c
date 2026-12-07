#include <stdio.h>
#include "pico/stdlib.h"

#include "can_pico_2209.h"
#include "stepper.h"


int main()
{
    sleep_ms(100);
    init_can_pico_2209();
    stdio_init_all();

    sleep_ms(100);

    complete_init_stepper();
    assert(stepper_api_version());

    read_gstat();
    write_register(GSTAT, 1);
    read_gstat();

    read_gconf();
    printf("Init complete\n");

    write_register(SGTHRS, 10);

    read_ioin();
    read_chopconf();
    read_drv_status();
    read_otp_read();
    
    enable_motor();

    home(170);

    write_register(SGTHRS, 10);

    sleep_ms(2000);

    travel_mm(toward, 40);

    sleep_ms(1000);

    travel_mm(away, 40);

    disable_motor();

    printf("done!\n");

}
