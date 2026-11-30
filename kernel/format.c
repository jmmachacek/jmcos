#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "format.h"

static void write_string(format_putc_fn putc, void *context, const char *str) {
    while (*str != '\0') {
        putc(context, *str++);
    }
}

static void write_unsigned(
    format_putc_fn putc, void *context, uint64_t value, unsigned int base, size_t width
) {
    static const char digits[] = "0123456789abcdef";
    char buf[20];
    size_t len = 0;

    do {
        buf[len++] = digits[value % base];
        value /= base;
    } while (value != 0);

    while (width > len) {
        putc(context, '0');
        --width;
    }

    while (len > 0) {
        putc(context, buf[--len]);
    }
}

void format_writev(format_putc_fn putc, void *context, const char *format, va_list args) {
    while (*format != '\0') {
        if (*format != '%') {
            putc(context, *format++);
            continue;
        }

        const char *start = format++;
        bool padded = *format == '0';
        size_t width = 0;
        if (padded) {
            ++format;
            while (*format >= '0' && *format <= '9') {
                width = width * 10 + (*format++ - '0');
            }
        }

        bool long_value = *format == 'l';
        if (long_value) {
            ++format;
        }

        if (*format == 'u' || *format == 'x') {
            uint64_t value = long_value ? va_arg(args, unsigned long) : va_arg(args, unsigned int);
            write_unsigned(putc, context, value, *format == 'u' ? 10u : 16u, width);
            ++format;
            continue;
        }

        if (padded || long_value) {
            write_string(putc, context, start);
            return;
        }

        switch (*format) {
        case 's': {
            const char *str = va_arg(args, const char *);
            write_string(putc, context, str);
            break;
        }
        case 'c': {
            putc(context, (char)va_arg(args, int));
            break;
        }
        case '%': {
            putc(context, '%');
            break;
        }
        default: {
            write_string(putc, context, start);
            return;
        }
        }

        ++format;
    }
}
