#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/watchdog.h"

#include "can_pico_2209.h"
#include "stepper.h"
#include "can_demo.h"

int main()
{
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

    // Setup the CAN receiver on core 0
    setupCANRX(rx_handler) ;

    // Add thread to scheduler, and start it
    pt_add(protothread_watchdog) ;

    PT_INIT(&pt_sched) ;
    PT_SCHEDULE(protothread_sched(&pt_sched));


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

    travel_mm(away, 20);

    disable_motor();

    printf("done!\n");

}
