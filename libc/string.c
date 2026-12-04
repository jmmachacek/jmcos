#include <stdint.h>
#include <string.h>

size_t strlen(const char *str) {
    size_t len = 0;
    while (str[len] != '\0') {
        ++len;
    }
    return len;
}

int strcmp(const char *lhs, const char *rhs) {
    while (*lhs && (*lhs == *rhs)) {
        ++lhs;
        ++rhs;
    }
    return (unsigned char)*lhs - (unsigned char)*rhs;
}

char *strchr(const char *str, int ch) {
    char c = ch;
    while (*str != c) {
        if (!*str) {
            return NULL;
        }
        ++str;
    }
    return (char *)str;
}

int memcmp(const void *lhs, const void *rhs, size_t count) {
    const unsigned char *a = lhs;
    const unsigned char *b = rhs;
    for (size_t i = 0; i < count; ++i) {
        if (a[i] != b[i]) {
            return a[i] - b[i];
        }
    }
    return 0;
}

void *memset(void *dest, int ch, size_t count) {
    unsigned char *d = dest;
    unsigned char c = ch;
    for (size_t i = 0; i < count; ++i) {
        d[i] = c;
    }
    return dest;
}

void *memcpy(void *dest, const void *src, size_t count) {
    unsigned char *d = dest;
    const unsigned char *s = src;
    for (size_t i = 0; i < count; ++i) {
        d[i] = s[i];
    }
    return dest;
}

void *memmove(void *dest, const void *src, size_t count) {
    unsigned char *d = dest;
    const unsigned char *s = src;
    if ((uintptr_t)d <= (uintptr_t)s) {
        for (size_t i = 0; i < count; ++i) {
            d[i] = s[i];
        }
    } else {
        for (size_t i = count; i > 0; --i) {
            d[i - 1] = s[i - 1];
        }
    }
    return dest;
}
