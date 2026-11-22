#ifndef JMCOS_CONSOLE_H
#define JMCOS_CONSOLE_H

#include <stdbool.h>
#include <stddef.h>

#include "limine.h"

struct console {
    const struct limine_framebuffer *fb;
    uint64_t col;
    uint64_t row;
    uint32_t fg_color;
    uint32_t bg_color;
    uint16_t scale;
};

void console_putc(struct console *con, char c);

void console_write(struct console *con, const char *text);

void console_write_u64(struct console *con, uint64_t value);

void console_write_hex64(struct console *con, uint64_t value);

void console_writef(struct console *con, const char *format, ...);

void console_clear(struct console *con);

bool console_toggle_cursor(struct console *con, size_t cells_back);

#endif
