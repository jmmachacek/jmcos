#ifndef JMCOS_KEYBOARD_H
#define JMCOS_KEYBOARD_H

#include <stdbool.h>
#include <stdint.h>

void keyboard_on_irq(void);

bool keyboard_read_scancode(uint8_t *out);

enum keyboard_key {
    KEY_LEFT = 0x100,
    KEY_RIGHT,
    KEY_DELETE,
};

bool keyboard_read_key(int *out);

#endif
