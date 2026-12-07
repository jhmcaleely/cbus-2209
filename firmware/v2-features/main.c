#include <stdio.h>
#include "pico/stdlib.h"

#include "can_pico_2209.h"
#include "stepper.h"


int main()
{
    init_can_pico_2209();
    stdio_init_all();

    complete_init_stepper();
    assert(stepper_api_version());

    if (accounted_write(TCOOLTHRS, 0xfffff)) {
        printf("TCOOLTHRS: 0xfffff\n");
    }
    if (accounted_write(SGTHRS, 0x98)) {
        printf("SGTHRS: 0x98\n");
    }

    read_gstat();
    write_register(GSTAT, 1);
    read_gstat();

    read_gconf();
    printf("Init complete\n");

    read_ioin();
    read_chopconf();
    read_drv_status();
    read_otp_read();
    
    enable_motor();

    home(0x98);

//    travel_mm(away, 16);
//    travel_mm(toward, 16);

    disable_motor();

    printf("done!\n");

}
