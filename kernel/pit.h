#ifndef JMCOS_PIT_H
#define JMCOS_PIT_H

#include <stdint.h>

#include "cpu.h"

#define PIT_TICKS_PER_SECOND 100u

void pit_init(void);

void pit_entry(void);

void pit_on_irq(struct cpu_context *frame);

uint64_t pit_get_ticks(void);

#endif
