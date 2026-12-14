#include "hardware/irq.h"
#include "can_demo.h"

// A modified scheduler
struct pt pt_sched ;
// second core
struct pt pt_sched1 ;

int pt_executed, pt_executed1;
