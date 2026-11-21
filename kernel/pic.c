#include <stdint.h>

#include "io.h"
#include "pic.h"

void pic_init() {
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

void pic_eoi_master() {
    // send EOI to master PIC to acknowledge the interrupt
    outb(0x20, 0x20);
}
