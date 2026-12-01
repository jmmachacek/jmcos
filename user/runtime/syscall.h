#ifndef JMCOS_USER_SYSCALL_H
#define JMCOS_USER_SYSCALL_H

#include <stddef.h>
#include <stdint.h>
#include <sys/syscall.h>

static inline long raw_syscall3(
    long number, unsigned long arg1, unsigned long arg2, unsigned long arg3
) {
    __asm__ volatile("int %[vector]"
        : "+a"(number)
        : "D"(arg1), "S"(arg2), "d"(arg3), [vector] "i"(SYSCALL_VECTOR)
        : "memory");
    return number;
}

static inline long write(int fd, const void *buffer, size_t count) {
    return raw_syscall3(SYSCALL_WRITE, (unsigned long)fd, (uintptr_t)buffer, count);
}

#endif
