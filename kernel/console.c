#include "console.h"
#include "font.h"
#include "graphics.h"

void console_putc(struct console *con, char c) {
    uint64_t total_cols = con->fb->width / 8;
    uint64_t total_rows = con->fb->height / 8;
    if (total_cols == 0 || total_rows == 0) {
        return;
    }

    if (c == '\n' || con->col == total_cols) {
        con->col = 0;
        ++con->row;

        if (con->row == total_rows) {
            scroll_up(con->fb, 8, con->bg_color);
            con->row = total_rows - 1;
            fill_rect(con->fb, 0, con->row * 8, con->fb->width, con->fb->height - con->row * 8,
                      con->bg_color);
        }

        if (c == '\n') {
            return;
        }
    }

    uint64_t x = con->col * 8;
    uint64_t y = con->row * 8;
    fill_rect(con->fb, x, y, 8, 8, con->bg_color);
    draw_glyph8(con->fb, x, y, font[(unsigned char)c], con->fg_color);
    ++con->col;
}

void console_write(struct console *con, const char *text) {
    while (*text != '\0') {
        console_putc(con, *text++);
    }
}

void console_write_u64(struct console *con, uint64_t value) {
    if (value == 0) {
        console_putc(con, '0');
        return;
    }

    char buf[20];
    uint64_t i = 0;

    while (value > 0) {
        buf[i++] = '0' + (value % 10);
        value /= 10;
    }

    while (i > 0) {
        console_putc(con, buf[--i]);
    }
}

void console_write_hex64(struct console *con, uint64_t value) {
    console_putc(con, '0');
    console_putc(con, 'x');

    static const char digits[20] = "0123456789abcdef";
    for (uint64_t shift = 64; shift > 0; shift -= 4) {
        console_putc(con, digits[(value >> (shift - 4)) & 0xFu]);
    }
}

void console_clear(struct console *con) {
    fill_rect(con->fb, 0, 0, con->fb->width, con->fb->height, con->bg_color);
    con->col = 0;
    con->row = 0;
}
