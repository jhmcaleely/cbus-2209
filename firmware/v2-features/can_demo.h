#ifndef CAN_DEMO_H
#define CAN_DEMO_H

#include "pt.h"

int pt_add( char (*pf)(struct pt *pt));
PT_THREAD (protothread_sched(struct pt *pt));

extern struct pt pt_sched;

PT_THREAD (protothread_watchdog(struct pt *pt));
void rx_handler();
void setupCANRX(irq_handler_t handler);

#endif // CAN_DEMO_H
