#include "cbus-2209.h"

#include "stepper.h"

void motor_sequence() {

    read_ioin();
    read_chopconf();
    read_drv_status();
    read_otp_read();
    
    enable_motor();

    write_register(SGTHRS, 10);

    travel_mm(away, 20);

    disable_motor();
}
