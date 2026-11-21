#include "pit.h"
#include "io.h"

void pit_init() {
    // select channel 0 in periodic mode
    outb(0x43, 0x34);

    // PIT frequency is 1.193 MHz -> divide by 11932 to get 100 ticks per second
    outb(0x40, 11932u & 0xFFu);
    outb(0x40, 11932u >> 8);
}
