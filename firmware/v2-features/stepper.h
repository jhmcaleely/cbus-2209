#ifndef stepper_h
#define stepper_h

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

extern const bool away;
extern const bool toward;

void complete_init_stepper();
void enable_motor();
void disable_motor();
void dance();
void move(bool dir, int distance, int delay);
void step_motor();
void rotate(bool direction, size_t steps);
void accel_rotate(size_t steps);
void travel_mm(bool direction, size_t mm);
void home(size_t current_threshold);
void reset_stepper_pio();

enum TMC2209registers {
    GCONF = 0x00,
    GSTAT = 0x01,
    IFCNT = 0x02,
    NODECONF = 0x03,
    OTP_PROG = 0x04,
    OTP_READ = 0x05,
    IOIN = 0x06,
    FACTORY_CONF = 0x07,

    IHOLD_IRUN = 0x10,
    TPOWERDOWN = 0x11,
    TSTEP = 0x12,
    TPWMTHRS = 0x13,
    VACTUAL = 0x22,

    TCOOLTHRS = 0x14,
    SGTHRS = 0x40,
    SG_RESULT = 0x41,
    COOLCONF = 0x42,

    MSCNT = 0x6A,
    MSCURACT = 0x6B,

    CHOPCONF = 0x6C,
    DRV_STATUS = 0x6F,
    PWMCONF = 0x70,
    PWM_SCALE = 0x71,
    PWM_AUTO = 0x72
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

struct GSTAT {
    uint32_t reset: 1;
    uint32_t drv_err: 1;
    uint32_t uv_cp: 1;
    uint32_t : 29;
};

struct OTP_READ {
    uint32_t otp_fclktrim: 5;
    uint32_t otp_OTTRIM: 1;
    uint32_t otp_internalRsense: 1;
    uint32_t otp_tbl: 1;

    uint32_t otp_pwm_grad: 4;
    uint32_t otp_pwm_autograd: 1;
    uint32_t otp_tpwmthrs: 3;
    uint32_t otp_pwm_ofs: 1;
    
    uint32_t otp_pwm_reg: 1;
    uint32_t otp_pwm_freq: 1;
    uint32_t otp_iholddelay: 2;
    uint32_t otp_ihold: 2;
    uint32_t otp_en_SpreadCycle: 1;
    uint32_t : 8;
};

struct OTP_READ_coolthrs {
    uint32_t otp_fclktrim: 5;
    uint32_t otp_OTTRIM: 1;
    uint32_t otp_internalRsense: 1;
    uint32_t otp_tbl: 1;

    uint32_t chopconf_toff: 4;
    uint32_t chopconf_hstrt: 3;
    uint32_t chopconf_hend: 2;

    uint32_t otp_pwm_reg: 1;
    uint32_t otp_pwm_freq: 1;
    uint32_t otp_iholddelay: 2;
    uint32_t otp_ihold: 2;
    uint32_t otp_en_SpreadCycle: 1;
    uint32_t : 8;
};
    

struct CHOPCONF {
    uint32_t toff: 4;
    uint32_t hstrt: 3;
    uint32_t hend: 4;
    uint32_t : 4;
    uint32_t tbl: 2;
    uint32_t vsense: 1;
    uint32_t : 6;
    uint32_t mres: 4;
    uint32_t intpol: 1;
    uint32_t dedge: 1;
    uint32_t diss2g: 1;
    uint32_t diss2vs: 1;
};

struct IOIN {
    uint32_t enn: 1;
    uint32_t : 1;
    uint32_t ms1: 1;
    uint32_t ms2: 1;
    uint32_t diag: 1;
    uint32_t : 1;
    uint32_t pdn_uart: 1;
    uint32_t step: 1;
    uint32_t spread_en: 1;
    uint32_t dir: 1;
    uint32_t : 14;
    uint32_t version: 8;
};

struct DRV_STATUS {
    uint32_t otpw: 1;
    uint32_t ot: 1;
    uint32_t s2ga: 1;
    uint32_t s2gb: 1;
    uint32_t s2vsa: 1;
    uint32_t s2vsb: 1;
    uint32_t ola: 1;
    uint32_t olb: 1;
    uint32_t t120: 1;
    uint32_t t143: 1;
    uint32_t t150: 1;
    uint32_t t157: 1;
    uint32_t : 4;
    uint32_t cs_actual: 5;
    uint32_t : 3;
    uint32_t : 6;
    uint32_t stealth: 1;
    uint32_t stst: 1;
};

bool read_register(uint8_t reg, uint32_t* value);
void write_register(uint8_t reg, uint32_t value);
bool accounted_write(uint8_t reg, uint32_t value);
bool stepper_api_version();

void read_gconf();
void read_gstat();
void read_chopconf();
void read_ioin();
void read_drv_status();
void read_otp_read();

#endif