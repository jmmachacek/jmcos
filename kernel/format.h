#ifndef JMCOS_FORMAT_H
#define JMCOS_FORMAT_H

#include <stdarg.h>

typedef void (*format_putc_fn)(void *context, char c);

void format_writev(format_putc_fn putc, void *context, const char *format, va_list args);

#endif
