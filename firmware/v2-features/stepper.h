#ifndef stepper_h
#define stepper_h

#include <stdint.h>
#include <stdbool.h>

extern const bool away;
extern const bool toward;

void complete_init_stepper();
void enable_motor();
void disable_motor();
void dance();
void move(bool dir, int distance, int delay);
void step_motor();
void rotate(bool direction);

enum TMC2209registers {
    GCONF = 0x00,
    IFCNT = 0x02,
    IOIN = 0x06,
    TCOOLTHRS = 0x14,
    SGTHRS = 0x40,
    SG_RESULT = 0x41,
};

struct GCONF {
    uint32_t I_scale_analog: 1;
    uint32_t internal_Rsense: 1;
    uint32_t en_SpreadCycle: 1;
    uint32_t shaft: 1;
    uint32_t index_otpw: 1;
    uint32_t index_step: 1;
    uint32_t pdn_disable: 1;
    uint32_t mstep_reg_select: 1;
    uint32_t multistep_filt: 1;
    uint32_t test_mode: 1;
    uint32_t : 22;
};

bool read_register(uint8_t reg, uint32_t* value);
void write_register(uint8_t reg, uint32_t value);
bool accounted_write(uint8_t reg, uint32_t value);
void assert_stepper_api();

void read_gconf();


#endif