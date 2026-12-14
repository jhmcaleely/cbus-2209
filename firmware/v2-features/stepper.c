#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <pico/stdlib.h>

#include "can_pico_2209.h"
#include "stepper.h"
#include <steps.pio.h>
#include <pulse_length.pio.h>

#include <hardware/gpio.h>
#include <hardware/pio.h>
#include <hardware/clocks.h>
#include <hardware/uart.h>
#include <hardware/dma.h>

#include <pico/sync.h>

const int direction = DIRECTION_GPIO;
const int step = STEP_GPIO;
const int enable = ENABLE_GPIO;
const int idx = IDX_GPIO;
const int diag = DIAG_GPIO;

const int uart_rx = UART_RX_GPIO;
const int uart_tx = UART_TX_GPIO;

const int ms1 = MS1_GPIO;
const int ms2 = MS2_GPIO;

int micro_steps = 8;

const bool away = false;
const bool toward = true;

uint program_offset = 0;

uint global_baudrate = 100000;

const uint8_t preamble = 0x05;

uint8_t tmc2209crc_accumulate(uint8_t payload, uint8_t crc);

semaphore_t stepper_step_sem;

size_t current_threshold = 0;

void init_uart_hw() {
    uart_init(uart1, global_baudrate);

    gpio_set_function(uart_tx, UART_FUNCSEL_NUM(uart1, uart_tx));
    gpio_set_function(uart_rx, UART_FUNCSEL_NUM(uart1, uart_rx));
}

uint32_t pulse_length = 10;

void stepper_step_irq_handler() {
    printf("\r\n** stepper step irq %d\n", pulse_length);
    pio_interrupt_clear(pio0, 0);
    sem_release(&stepper_step_sem);
}

void stepper_diag_irq_handler() {
    //disable_motor();
    busy_wait_us_32(100);
    printf("\r\n** stepper diag irq\n");
 //   read_ioin();
    pio_sm_set_enabled(pio0, 0, false);
    sem_release(&stepper_step_sem);
}

void init_steps_pio() {
    PIO pio = pio0;
    uint sm = pio_claim_unused_sm(pio, true);
    program_offset = pio_add_program(pio, &steps_program);
    pio_sm_config c = steps_program_get_default_config(program_offset);


    sm_config_set_clkdiv_int_frac(&c, 750, 0);

    irq_add_shared_handler(pio_get_irq_num(pio, 0), stepper_step_irq_handler, PICO_SHARED_IRQ_HANDLER_DEFAULT_ORDER_PRIORITY);
    pio_set_irqn_source_enabled(pio, 0, pis_interrupt0, true);
    irq_set_enabled(pio_get_irq_num(pio, 0), true);

    pio_sm_init(pio, sm, program_offset, &c);
    pio_sm_set_enabled(pio, sm, true);
}
size_t pulse_length_start = 0;

void init_pulse_length_pio() {
    PIO pio = pio0;
    uint sm = pio_claim_unused_sm(pio, true);
    program_offset = pio_add_program(pio, &pulse_length_program);
    pulse_length_start = program_offset;
    pio_sm_config c = pulse_length_program_get_default_config(program_offset);
    sm_config_set_clkdiv_int_frac(&c, 750, 0);

    sm_config_set_set_pins(&c, step, 1);
    sm_config_set_sideset_pins(&c, 0);
    pio_sm_set_consecutive_pindirs(pio, sm, step, 1, true);
    sm_config_set_out_special(&c, true, false, false);
    pio_gpio_init(pio, step);

    pio_sm_init(pio, sm, program_offset, &c);
    pio_sm_set_enabled(pio, sm, true);
}

void configure_pulse_length(size_t length);

void complete_init_stepper() {
    
    gpio_init(direction);
    gpio_set_dir(direction, GPIO_OUT);
    gpio_put(direction, true);

    gpio_init(idx);
    gpio_set_dir(idx, GPIO_IN);

    gpio_init(diag);
    gpio_set_dir(diag, GPIO_IN);

    gpio_set_irq_enabled_with_callback(diag, GPIO_IRQ_EDGE_RISE, true, &stepper_diag_irq_handler);

    gpio_init(ms1);
    gpio_set_dir(ms1, GPIO_OUT);
    gpio_put(ms1, false);

    gpio_init(ms2);
    gpio_set_dir(ms2, GPIO_OUT);
    gpio_put(ms2, false);

    init_steps_pio();
    init_pulse_length_pio();

    init_uart_hw();
    bool uart_interface_configured = false;
    struct GCONF gconf;
    memset(&gconf, 0, sizeof(gconf));
    gconf.I_scale_analog = 1;
    gconf.pdn_disable = 1;
    gconf.multistep_filt = 1;

    uart_interface_configured = accounted_write(GCONF, *((uint32_t*)&gconf));
    assert(uart_interface_configured);

    sem_init(&stepper_step_sem, 0, 1);

    configure_pulse_length(2);

}

uint32_t *pulse_length_location = &pulse_length;

void configure_pulse_length(size_t length) {
    pulse_length = length;

    dma_channel_config c = dma_channel_get_default_config(0);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
    channel_config_set_read_increment(&c, false);
    channel_config_set_write_increment(&c, false);
    channel_config_set_dreq(&c, DREQ_PIO0_TX1);
    channel_config_set_chain_to(&c, 1);
    dma_channel_configure(
        0,
        &c,
        &pio0->txf[1],
        pulse_length_location,
        1,
        false
    );

    dma_channel_config c1 = dma_channel_get_default_config(1);
    channel_config_set_transfer_data_size(&c1, DMA_SIZE_32);
    channel_config_set_read_increment(&c1, false);
    channel_config_set_write_increment(&c1, false);
    channel_config_set_chain_to(&c1, 0);
    dma_channel_configure(
        1,
        &c1,
        &dma_hw->ch[0].read_addr,
        &pulse_length_location,
        1,
        false
    );
}

void enable_motor() {
    gpio_put(enable, false);
}

void disable_motor() {
    gpio_put(enable, true);
}

void step_motor() {
    gpio_put(step, false);
    sleep_us(40);
    gpio_put(step, true);
    sleep_us(40);
    if (gpio_get(diag)) {
        printf("help!\n");
    }
}

void step_pio_speed(size_t steps, size_t speed) {

    uint fifo_level = pio_sm_get_tx_fifo_level(pio0, 0);
    printf("FIFO level: %u\n", fifo_level);

    pulse_length = speed;
    pio_sm_put_blocking(pio0, 0, steps * micro_steps);

#if 0
    size_t counter = 0;
    uint32_t results[5];
    while (!sem_try_acquire(&stepper_step_sem)) {
        uint32_t reg;
        read_register(SG_RESULT, &reg);
        results[counter % 5] = reg;


        uint32_t tstep;
        read_register(TSTEP, &tstep);
        printf("TSTEP = %-3d\n", tstep);


        if (counter % 5 == 0) {
//            printf("Last 5 SG_RESULT values: ");
//            for (size_t i = 0; i < 5; i++) {
//                printf("%-3d ", results[i]);
//            }
            size_t sum = results[0] + results[1] + results[2] + results[3] + results[4];
            size_t average = sum / 5;
            printf("Averaged sg_result = %-3d (current_threshold = %-3d)\n", average, current_threshold);
        }

        busy_wait_us(1000);
        counter++;

    }
    printf("\n");
#else
    busy_wait_us(1000);
//    sem_acquire_blocking(&stepper_step_sem);
#endif
}

void step_pio(size_t steps) {

    step_pio_speed(steps, 2);
}


void accel_rotate(size_t steps) {
    size_t accel_step = steps / 5;
    step_pio_speed(accel_step, 50);
    step_pio_speed(accel_step, 20);
    step_pio_speed(accel_step, 10);
    step_pio_speed(accel_step, 7);
    step_pio_speed(accel_step, 5);
}

void decel_rotate(size_t steps) {
    size_t decel_step = steps / 5;
    step_pio_speed(decel_step, 5);
    step_pio_speed(decel_step, 7);
    step_pio_speed(decel_step, 10);
    step_pio_speed(decel_step, 20);
    step_pio_speed(decel_step, 50);
}

const size_t steps_per_mm = 200;

void travel_mm(bool dir, size_t mm) {
    dma_channel_start(0);
    gpio_put(direction, dir);

    accel_rotate(4 * steps_per_mm);
    step_pio_speed((mm - 8) * steps_per_mm, 4);
    decel_rotate(4 * steps_per_mm);
}

void rotate(bool dir, size_t steps) {
    gpio_put(direction, dir);
#if 0
    for (int i = 0; i < 200; i++) {
        for (int m = 0; m < micro_steps; m++) {
            step_motor();
        }
    }
#else
    step_pio(steps);
#endif
}

void move(bool dir, int distance, int delay) {
    gpio_put(direction, dir);

    int micro_steps_taken = 0;
    int cycles = 0;

    step_pio(distance);

    micro_steps_taken += distance * micro_steps;
    int full_steps = micro_steps_taken / micro_steps;
    int rotations = full_steps / 200;

    printf("microsteps: %d\n", micro_steps_taken);
    printf("cycles: %d\n", cycles);
    printf("full steps: %d\n", full_steps);
    printf("rotations: %d\n", rotations);
}

void dance() {
    move(away, 1000, 10);
    move(toward, 1000, 1);
}

uint8_t tmc2209crc_accumulate(uint8_t payload, uint8_t crc) {
    for (size_t j = 0; j < 8; j++) {
        if ((crc >> 7) ^ (payload & 0x01)) {
            crc = (crc << 1) ^ 0x07;
        } else {
            crc = (crc << 1);
        }
        payload = payload >> 1;
    }
    return crc;
}


bool validate_reply(uint8_t* reply, uint8_t address_request) {

    uint8_t reply_crc = 0;
    for (int i = 0; i < 7; i++) {
        reply_crc = tmc2209crc_accumulate(reply[i], reply_crc);
    }
    if (reply[7] != reply_crc) {
        printf("invalid crc\n");
        return false;
    }
    if ((reply[0] & 0x0f) != preamble) {
        printf("invalid preamble\n");
        return false;
    }
    if (reply[1] != 0xFF) {
        printf("invalid master address\n");
        return false;
    }
    if ((reply[2] & 0x80) != 0x0) {
        printf("invalid request address\n");
        return false;
    }
    if ((reply[2] & 0x7f) != address_request) {
        printf("incorrect request address\n");
        return false;
    }
    return true;
}

void uart_tmc2209_put_byte(uint8_t byte, uint8_t* crc) {
    if (crc) {
        *crc = tmc2209crc_accumulate(byte, *crc);
    }
    uart_putc_raw(uart1, byte);
    uint8_t loop = uart_getc(uart1);
    if (byte != loop) {
        printf("UART loopback error: sent 0x%02x, received 0x%02x\n", byte, loop);
    }
}

uint8_t uart_tmc2209_get_byte() {
    return uart_getc(uart1);
}

bool read_register(uint8_t reg, uint32_t* value) {

    uint8_t wire_address = reg & 0x7f;
    uint8_t message[4] = { preamble, 0x00, wire_address ,0 };

    for (size_t m = 0; m < 3; m++) {
        uart_tmc2209_put_byte(message[m], &message[3]);
    }
    uart_tmc2209_put_byte(message[3], NULL);

    uint8_t reply_message[8];
    for (int i = 0; i < 8; i++) {
        reply_message[i] = uart_tmc2209_get_byte();
    }

    bool valid = validate_reply(reply_message, reg);
    if (valid) {
        *value  = reply_message[3] << 24;
        *value |= reply_message[4] << 16;
        *value |= reply_message[5] << 8;
        *value |= reply_message[6];
    }
    busy_wait_us_32(1000);
//    sleep_ms(1);
    return valid;
}

void write_register(uint8_t reg, uint32_t value) {

    uint8_t wire_address = reg & 0x7f;
    uint8_t message[8] = { preamble, 0x00, wire_address | 0x80
                         , (value & 0xff000000) >> 24
                         , (value & 0x00ff0000) >> 16
                         , (value & 0x0000ff00) >> 8
                         , (value & 0x000000ff)
                         , 0 };

    for (size_t m = 0; m < 7; m++) {
        uart_tmc2209_put_byte(message[m], &message[7]);
    }
    uart_tmc2209_put_byte(message[7], NULL);
    busy_wait_us_32(1000);

    // sleep_ms(1);
}

bool accounted_write(uint8_t reg, uint32_t value) {

    uint32_t dgram_value;
    bool read_valid = read_register(IFCNT, &dgram_value);
    uint8_t dgrams = dgram_value & 0xff;
    if (read_valid) {
        write_register(reg, value);
    }
    read_valid |= read_register(IFCNT, &dgram_value);
    if (read_valid) {
        uint8_t dgrams_after = dgram_value & 0xff;
        return ++dgrams == dgrams_after;
    }
    return false;
}

bool stepper_api_version() {
    struct IOIN ioin;
    if (read_register(IOIN, ((uint32_t*)&ioin))) {
        return ioin.version == 0x21;
    }
    return false;
}

void read_chopconf() {
    struct CHOPCONF chopconf;
    if (read_register(CHOPCONF, ((uint32_t*)&chopconf))) {
        printf("CHOPCONF: %x\n", *((uint32_t*)&chopconf));
        printf("\tTOFF %x\n", chopconf.toff);
        printf("\tHSTRT %x\n", chopconf.hstrt);
        printf("\tHEND %x\n", chopconf.hend);
        printf("\tTBL %x\n", chopconf.tbl);
        printf("\tVSENSE %x\n", chopconf.vsense);
        printf("\tMRES %x\n", chopconf.mres);
        printf("\tINTPOL %x\n", chopconf.intpol);
        printf("\tDEDGE %x\n", chopconf.dedge);
        printf("\tDISS2G %x\n", chopconf.diss2g);
        printf("\tDISS2VS %x\n", chopconf.diss2vs);
    }
}

void read_gconf() {
    struct GCONF gconf;
    if (read_register(GCONF, ((uint32_t*)&gconf))) {
        uint32_t i_scale_analog = gconf.I_scale_analog;
        uint32_t internal_rsense = gconf.internal_Rsense;
        uint32_t en_SpreadCycle = gconf.en_SpreadCycle; 
        uint32_t shaft = gconf.shaft;
        uint32_t index_otpw = gconf.index_otpw;
        uint32_t index_step = gconf.index_step;
        uint32_t pdn_diable = gconf.pdn_disable;
        uint32_t mstep_reg_select = gconf.mstep_reg_select;
        uint32_t multistep_filt = gconf.multistep_filt;
        uint32_t test_mode = gconf.test_mode;
        printf("GCONF %x:\n", *((uint32_t*)&gconf));
        printf("\tI_SCALE_ANALOG %x\n", i_scale_analog);
        printf("\tINTERNAL_RSENSE %x\n", internal_rsense);
        printf("\tEN_SPREADCYCLE %x\n", en_SpreadCycle);
        printf("\tSHAFT %x\n", shaft);
        printf("\tINDEX_OTPW %x\n", index_otpw);
        printf("\tINDEX_STEP %x\n", index_step);
        printf("\tPDN_DISABLE %x\n", pdn_diable);
        printf("\tMSTEP_REG_SELECT %x\n", mstep_reg_select);
        printf("\tMULTISTEP_FILT %x\n", multistep_filt);
        printf("\tTEST_MODE %x\n", test_mode);
    }
}

void read_ioin() {
    struct IOIN ioin;
    if (read_register(IOIN, ((uint32_t*)&ioin))) {
        printf("IOIN: %x\n", *((uint32_t*)&ioin));
        printf("\tENN %x\n", ioin.enn);
        printf("\tMS1 %x\n", ioin.ms1);
        printf("\tMS2 %x\n", ioin.ms2);
        printf("\tDIAG %x\n", ioin.diag);
        printf("\tPDN_UART %x\n", ioin.pdn_uart);
        printf("\tSTEP %x\n", ioin.step);
        printf("\tSPREAD_EN %x\n", ioin.spread_en);
        printf("\tDIR %x\n", ioin.dir);
        printf("\tVERSION %x\n", ioin.version);
    }
}

void read_drv_status() {
    struct DRV_STATUS drv_status;
    if (read_register(DRV_STATUS, ((uint32_t*)&drv_status))) {
        printf("DRV_STATUS: %x\n", *((uint32_t*)&drv_status));
        printf("\tOTPW %x\n", drv_status.otpw);
        printf("\tOT %x\n", drv_status.ot);
        printf("\tS2GA %x\n", drv_status.s2ga);
        printf("\tS2GB %x\n", drv_status.s2gb);
        printf("\tS2VSA %x\n", drv_status.s2vsa);
        printf("\tS2VSB %x\n", drv_status.s2vsb);
        printf("\tOLA %x\n", drv_status.ola);
        printf("\tOLB %x\n", drv_status.olb);
        printf("\tT120 %x\n", drv_status.t120);
        printf("\tT143 %x\n", drv_status.t143);
        printf("\tT150 %x\n", drv_status.t150);
        printf("\tT157 %x\n", drv_status.t157);
        printf("\tCS_ACTUAL %x\n", drv_status.cs_actual);
        printf("\tSTEALTH %x\n", drv_status.stealth);
        printf("\tSTST %x\n", drv_status.stst);
    }
}

void read_otp_read() {
    struct OTP_READ otp_read;
    if (read_register(OTP_READ, ((uint32_t*)&otp_read))) {

        if (otp_read.otp_en_SpreadCycle == 0) {
            struct OTP_READ_coolthrs* otp_read_coolthrs = (struct OTP_READ_coolthrs*)&otp_read;
            printf("OTP_READ (coolthrs): %x\n", *((uint32_t*)otp_read_coolthrs));
            printf("\tOTP_FCLKTRIM %x\n", otp_read_coolthrs->otp_fclktrim);
            printf("\tOTP_OTTRIM %x\n", otp_read_coolthrs->otp_OTTRIM);
            printf("\tOTP_INTERNALRSENSE %x\n", otp_read_coolthrs->otp_internalRsense);
            printf("\tOTP_TBL %x\n", otp_read_coolthrs->otp_tbl);
            printf("\tCHOPCONF_TOFF %x\n", otp_read_coolthrs->chopconf_toff);
            printf("\tCHOPCONF_HSTRT %x\n", otp_read_coolthrs->chopconf_hstrt);
            printf("\tCHOPCONF_HEND %x\n", otp_read_coolthrs->chopconf_hend);
            printf("\tOTP_PWM_REG %x\n", otp_read_coolthrs->otp_pwm_reg);
            printf("\tOTP_PWM_FREQ %x\n", otp_read_coolthrs->otp_pwm_freq);
            printf("\tOTP_IHOLDELAY %x\n", otp_read_coolthrs->otp_iholddelay);
            printf("\tOTP_IHOLD %x\n", otp_read_coolthrs->otp_ihold);
            printf("\tOTP_EN_SPREADCYCLE %x\n", otp_read_coolthrs->otp_en_SpreadCycle);
        } else {
            printf("OTP_READ: %x\n", *((uint32_t*)&otp_read));
            printf("\tOTP_FCLKTRIM %x\n", otp_read.otp_fclktrim);
            printf("\tOTP_OTTRIM %x\n", otp_read.otp_OTTRIM);
            printf("\tOTP_INTERNALRSENSE %x\n", otp_read.otp_internalRsense);
            printf("\tOTP_TBL %x\n", otp_read.otp_tbl);
            printf("\tOTP_PWM_GRAD %x\n", otp_read.otp_pwm_grad);
            printf("\tOTP_PWM_AUTOGRAD %x\n", otp_read.otp_pwm_autograd);
            printf("\tOTP_TPWMTHRS %x\n", otp_read.otp_tpwmthrs);
            printf("\tOTP_PWM_OFS %x\n", otp_read.otp_pwm_ofs);
            printf("\tOTP_PWM_REG %x\n", otp_read.otp_pwm_reg);
            printf("\tOTP_PWM_FREQ %x\n", otp_read.otp_pwm_freq);
            printf("\tOTP_IHOLDELAY %x\n", otp_read.otp_iholddelay);
            printf("\tOTP_IHOLD %x\n", otp_read.otp_ihold);
            printf("\tOTP_EN_SPREADCYCLE %x\n", otp_read.otp_en_SpreadCycle);
        }
    }
}

void read_gstat() {
    struct GSTAT gstat;
    if (read_register(GSTAT, ((uint32_t*)&gstat))) {
        printf("GSTAT: %x\n", *((uint32_t*)&gstat));
        printf("\tRESET %x\n", gstat.reset);
        printf("\tDRV_ERR %x\n", gstat.drv_err);
        printf("\tUV_CP %x\n", gstat.uv_cp);
    }
}

void reset_stepper_pio() {
    pio_sm_set_enabled(pio0, 0, false);

    pio_sm_clear_fifos(pio0, 0);
    pio_sm_restart(pio0, 0);
    pio_sm_exec(pio0, 0, pio_encode_jmp(0));
    pio_sm_set_enabled(pio0, 0, true);
}

void home(size_t threshold) {


    write_register(TPWMTHRS, 10);
    printf("Set TPWMTHRS to 10\n");

    write_register(TCOOLTHRS, 110);
    printf("Set TCOOLTHRS to 110\n");

    printf("Homing with threshold: %d\n", threshold);
    uint8_t sgthrs = threshold / 2;
    printf("Setting SGTHRS to %d\n", sgthrs);
    write_register(SGTHRS, sgthrs);
    current_threshold = threshold;

    dma_channel_start(0);
    gpio_put(direction, away);

    step_pio_speed(85 * steps_per_mm, 8);

    reset_stepper_pio();

    sleep_ms(10);

    gpio_put(direction, toward);

    enable_motor();

    step_pio_speed(5 * steps_per_mm, 20);
}
