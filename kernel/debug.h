#ifndef JMCOS_DEBUG_H
#define JMCOS_DEBUG_H

#include <stdint.h>

void debug_putc(uint8_t byte);

void debug_write(const char *str);

void debug_writef(const char *format, ...);

#endif
