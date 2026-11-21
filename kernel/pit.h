#ifndef JMCOS_PIT_H
#define JMCOS_PIT_H

#include <stdint.h>

#define PIT_TICKS_PER_SECOND 100u

void pit_init(void);

void pit_on_irq(void);

uint64_t pit_get_ticks(void);

#endif
