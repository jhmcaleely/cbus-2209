/**
 * V. Hunter Adams (vha3@cornell.edu)
 * 
 * CAN Transciever test code
 * 
 */

// Standard C libraries
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
// High-level pico libraries
#include "pico/stdlib.h"
#include "pico/multicore.h"
// Interface library to sys_clock (SDK 2.0.0 )
#include "hardware/clocks.h"
// Interface library to watchdog
#include "hardware/watchdog.h"
// CAN driver
#include "can_driver.h"
// Protothreads
#include "pt_cornell_rp2040_v1_4.h"
#include "cbus-2209.h"

#include "stepper.h"

//                                   USER GLOBALS
//
// Let's count sent/received transmissions in the ISR's
volatile int number_sent = 0 ;
volatile int number_received = 0 ;
volatile int number_missed = 0 ;

// Flag for indicating that it is unsafe to transmit
volatile int unsafe_to_tx = 1 ;



//                        USER INTERRUPT SERVICE ROUTINES
//
// ISR entered at the end of packet transmit.
void tx_handler() {
    // Abort/reset DMA channel, clear FIFO, clear PIO irq
    resetTransmitter() ;
    // Toggle the LED
    gpio_put(LED_PIN, !gpio_get(LED_PIN)) ;
    // Increment number of messages sent
    number_sent += 1 ;
    // Signal to thread that it is safe to transmit
    unsafe_to_tx = 0 ;
}
// ISR entered when a packet is available for attempted receipt.
void rx_handler() {
    // Abort/reset DMA channel
    resetReceiver() ;
    // Attempt packet receipt
    if (attemptPacketReceive()) {
        // Increment number of messages received
        number_received += 1 ;
        motor_sequence();
    }
    // Count number of rejected packets
    else {
        number_missed += 1 ;
    }
    // Clear the interrupt to receive the next message
    acceptNewPacket() ;
}

static char is_odd(int value) {
    return value & 1 ;
}

//                                 THREADS (USER CODE)
//
// Thread runs on core 1.
static PT_THREAD (protothread_send(struct pt *pt))
{
    PT_BEGIN(pt);

    // Brief delay before starting up
    sleep_ms(2000) ;

    cbus_payload[0] = 0x91;
    cbus_payload[1] = 0x01;
    cbus_payload[2] = 0x00;
    cbus_payload[3] = 0x00;
    cbus_payload[4] = 0x08;

    // How many packets should we send?
    static int number_to_send = 10;
      while(1) {
        // If packets remain . . .
        if (number_to_send) {
            // Indicate that it is unsafe to transmit
            unsafe_to_tx = 1 ;
            // Send a packet
            sendCBUSPacket() ;
            // Decrement the remaining number of packets to send ;
            number_to_send -= 1 ;
            cbus_payload[0] = number_to_send & 1 ? 0x91 : 0x90;
            cbus_payload[1] = 0x01;
            cbus_payload[2] = 0x00;
            cbus_payload[3] = 0x00;
            cbus_payload[4] = 0x08;

            sleep_ms(2000); // blink slowly

            // Wait until it's safe to send again
            while(unsafe_to_tx) {} ;
        }
        // If no packets remain, print some data
        else {
            sleep_ms(500) ;
            printf("Number sent: %d\n", number_sent) ;
            printf("Number received: %d\n", number_received) ;
            printf("Number rejected: %d\n\n", number_missed) ;
        }
      } 
  PT_END(pt);
}
// Thread runs on core 0
PT_THREAD (protothread_watchdog(struct pt *pt))
{
    PT_BEGIN(pt);

    // Enable the watchdog, requiring the watchdog to be updated every 1sec or the chip will reboot
    // second arg is pause on debug which means the watchdog will pause when stepping through code
    watchdog_enable(1000, 1);

      while(1) {
        sleep_ms(100) ;
        watchdog_update();
      } 
  PT_END(pt);
}
