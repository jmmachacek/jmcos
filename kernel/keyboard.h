#ifndef JMCOS_KEYBOARD_H
#define JMCOS_KEYBOARD_H

#include <stdbool.h>
#include <stdint.h>

void keyboard_on_irq(void);

bool keyboard_read_scancode(uint8_t *out);

bool keyboard_read_char(char *out);

#endif
