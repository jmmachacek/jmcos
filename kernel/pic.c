#include <stdint.h>

#include "io.h"
#include "pic.h"

void pic_init(void) {
    // to master PIC
    outb(0x20, 0x11);
    outb(0x21, 0x20);
    outb(0x21, 0x04);
    outb(0x21, 0x01);

    // to slave PIC
    outb(0xA0, 0x11);
    outb(0xA1, 0x28);
    outb(0xA1, 0x02);
    outb(0xA1, 0x01);

    // mask all interrupt requests
    outb(0x21, 0xFF);
    outb(0xA1, 0xFF);
}

void pic_eoi_master(void) {
    // send EOI to master PIC to acknowledge the interrupt
    outb(0x20, 0x20);
}

void pic_use_legacy_routing(void) {
    uint32_t low;
    uint32_t high;
    __asm__ volatile("rdmsr" : "=a"(low), "=d"(high) : "c"(0x1Bu));

    // clear APIC mode bits
    low &= ~(3u << 10);
    __asm__ volatile("wrmsr" : : "a"(low), "d"(high), "c"(0x1Bu) : "memory");
}

void pic_set_master_mask(uint8_t mask) {
    outb(0x21, mask);
}
