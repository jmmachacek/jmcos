#ifndef JMCOS_STRING_H
#define JMCOS_STRING_H

#include <stddef.h>

size_t strlen(const char *s);

int strcmp(const char *a, const char *b);

void *memcpy(void *dest, const void *src, size_t n);

void *memset(void *dest, int c, size_t n);

#endif
