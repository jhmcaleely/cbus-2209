#ifndef CAN_PICO_2209_H
#define CAN_PICO_2209_H

#define SYSTEM_CLOCK_RATE  128000

// GPIO pins

// CAN Transceiver
#define CAN_TX_PIN           2
// CAN RX = CAN_TX+1
#define TRANSCIEVER_SLNT_PIN 4

// Pico
#define LED_PIN          25

// Stepper Motor
#define DIRECTION_PIN    5
#define STEP_PIN         6
#define ENABLE_PIN       7
#define IDX_PIN          8
#define DIAG_PIN         9
#define MS1_PIN          14
#define MS2_PIN          15
#define UART_RX_PIN      21
#define UART_TX_PIN      20

void init_can_pico_2209(void);

#endif // CAN_PICO_2209_H