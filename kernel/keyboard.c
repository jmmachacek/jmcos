#include "keyboard.h"
#include "io.h"

static volatile uint8_t queue[64];
static volatile uint8_t head = 0;
static volatile uint8_t tail = 0;

void keyboard_on_irq(void) {
    uint8_t status = inb(0x64);
    if (!(status & 1)) {
        return;
    }

    uint8_t scancode = inb(0x60);
    uint8_t next_head = (head + 1u) & 63u;
    if (next_head == tail) {
        return;
    }

    queue[head] = scancode;
    head = next_head;
}

bool keyboard_read_scancode(uint8_t *out) {
    if (head == tail) {
        return false;
    }

    *out = queue[tail];
    tail = (tail + 1u) & 63u;
    return true;
}
