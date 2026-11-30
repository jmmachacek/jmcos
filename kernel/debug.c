#include <stdarg.h>
#include <stddef.h>

#include "debug.h"
#include "format.h"
#include "io.h"

void debug_putc(uint8_t byte) {
    outb(0xe9, byte);
}

void debug_write(const char *str) {
    while (*str != '\0') {
        debug_putc(*str++);
    }
}

static void debug_format_putc(void *context, char c) {
    (void)context;
    debug_putc((uint8_t)c);
}

void debug_writef(const char *format, ...) {
    va_list args;
    va_start(args, format);
    format_writev(debug_format_putc, NULL, format, args);
    va_end(args);
}
