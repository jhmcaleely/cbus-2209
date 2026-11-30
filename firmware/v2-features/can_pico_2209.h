#ifndef CAN_PICO_2209_H
#define CAN_PICO_2209_H

#define SYSTEM_CLOCK_RATE  128000

// GPIO

// CAN Transceiver
#define CAN_TX_GPIO           2
// CAN RX = CAN_TX+1
#define TRANSCIEVER_SLNT_GPIO 4

// Pico
#define LED_GPIO             25

// Stepper Motor
#define DIRECTION_GPIO        5
#define STEP_GPIO             6
#define ENABLE_GPIO           7
#define IDX_GPIO              8
#define DIAG_GPIO             9
#define MS1_GPIO             14
#define MS2_GPIO             15
#define UART_RX_GPIO         21
#define UART_TX_GPIO         20

void init_can_pico_2209(void);

#endif // CAN_PICO_2209_H