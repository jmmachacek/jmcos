#include "pit.h"
#include "io.h"

void pit_init(void) {
    // select channel 0 in periodic mode
    outb(0x43, 0x34);

    // PIT frequency is 1.193182 MHz
    uint16_t divisor = (1193182u + PIT_TICKS_PER_SECOND / 2u) / PIT_TICKS_PER_SECOND;
    outb(0x40, divisor & 0xFFu);
    outb(0x40, divisor >> 8);
}

static volatile uint64_t timer_ticks;

void pit_on_irq(void) {
    ++timer_ticks;
}

uint64_t pit_get_ticks(void) {
    return timer_ticks;
}
