#include <stdarg.h>

#include "console.h"
#include "font.h"
#include "graphics.h"

void console_putc(struct console *con, char c) {
    uint64_t cell_width = FONT_WIDTH * con->scale;
    uint64_t cell_height = FONT_HEIGHT * con->scale;
    uint64_t total_cols = con->fb->width / cell_width;
    uint64_t total_rows = con->fb->height / cell_height;
    if (total_cols == 0 || total_rows == 0) {
        return;
    }

    if (c == '\b') {
        if (con->col == 0) {
            if (con->row == 0) {
                return;
            }
            --con->row;
            con->col = total_cols;
        }

        --con->col;
        fill_rect(
            con->fb, con->col * cell_width, con->row * cell_height, cell_width, cell_height,
            con->bg_color
        );
        if (con->col == 0 && con->row > 0) {
            --con->row;
            con->col = total_cols;
        }
        return;
    }

    if (c == '\n' || con->col == total_cols) {
        con->col = 0;
        ++con->row;

        if (con->row == total_rows) {
            scroll_up(con->fb, cell_height, con->bg_color);
            con->row = total_rows - 1;
            fill_rect(
                con->fb, 0, con->row * cell_height, con->fb->width,
                con->fb->height - con->row * cell_height, con->bg_color
            );
        }
    }

    if (c == '\n') {
        return;
    }

    uint64_t x = con->col * cell_width;
    uint64_t y = con->row * cell_height;
    fill_rect(con->fb, x, y, cell_width, cell_height, con->bg_color);
    draw_glyph(con->fb, x, y, font[(unsigned char)c], con->fg_color, con->scale);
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
        console_putc(con, digits[(value >> (shift - 4)) & 0xfULL]);
    }
}

void console_writef(struct console *con, const char *format, ...) {
    va_list args;
    va_start(args, format);

    while (*format != '\0') {
        if (*format != '%') {
            console_putc(con, *format++);
            continue;
        }
        ++format;

        if (*format == 'l' && format[1] == 'u') {
            unsigned long value = va_arg(args, unsigned long);
            console_write_u64(con, value);
            format += 2;
            continue;
        }

        switch (*format) {
        case 's': {
            const char *str = va_arg(args, void *);
            console_write(con, str);
            break;
        }

        case 'c': {
            char c = va_arg(args, int);
            console_putc(con, c);
            break;
        }

        case 'u': {
            unsigned int value = va_arg(args, unsigned int);
            console_write_u64(con, value);
            break;
        }

        case '%': {
            console_putc(con, '%');
            break;
        }

        default: {
            console_write(con, format - 1);
            va_end(args);
            return;
        }
        }

        ++format;
    }

    va_end(args);
}

void console_clear(struct console *con) {
    fill_rect(con->fb, 0, 0, con->fb->width, con->fb->height, con->bg_color);
    con->col = 0;
    con->row = 0;
}

bool console_toggle_cursor(struct console *con, size_t cells_back) {
    uint64_t cell_width = FONT_WIDTH * con->scale;
    uint64_t cell_height = FONT_HEIGHT * con->scale;
    uint64_t total_cols = con->fb->width / cell_width;
    uint64_t total_rows = con->fb->height / cell_height;
    if (total_cols == 0 || total_rows == 0) {
        return false;
    }

    uint64_t row = con->row;
    uint64_t col = con->col;
    if (cells_back > 0) {
        uint64_t end = row * total_cols + col;
        if (cells_back > end) {
            return false;
        }
        uint64_t cell = end - cells_back;
        row = cell / total_cols;
        col = cell % total_cols;
    }

    const uint64_t cursor_width = 2;
    uint64_t x = col * cell_width;
    uint64_t y = row * cell_height;
    if (col == total_cols) {
        x -= cursor_width;
    }

    xor_rect(con->fb, x, y, cursor_width, cell_height, con->fg_color ^ con->bg_color);
    return true;
}
