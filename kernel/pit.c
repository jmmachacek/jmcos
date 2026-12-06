#include "pit.h"
#include "io.h"
#include "pic.h"
#include "process.h"

void pit_init(void) {
    // select channel 0 in periodic mode
    outb(0x43, 0x34);

    // PIT frequency is 1.193182 MHz
    uint16_t divisor = (1193182u + PIT_TICKS_PER_SECOND / 2u) / PIT_TICKS_PER_SECOND;
    outb(0x40, divisor & 0xFFu);
    outb(0x40, divisor >> 8);
}

static volatile uint64_t timer_ticks;

void pit_on_irq(struct cpu_context *frame) {
    ++timer_ticks;
    pic_eoi_master();

    if ((frame->cs & 3) == 3 && process_current() != NULL) {
        process_yield(frame);
    }
}

uint64_t pit_get_ticks(void) {
    return timer_ticks;
}
