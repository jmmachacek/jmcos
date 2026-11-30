#ifndef JMCOS_SYSCALL_H
#define JMCOS_SYSCALL_H

#include <stdint.h>

#include "console.h"
#include "paging.h"
#include "user.h"

struct syscall_frame {
    uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
    uint64_t rdi, rsi, rbp, rdx, rcx, rbx, rax;
    uint64_t rip, cs, rflags, rsp, ss;
};

void syscall_entry(void);

void syscall_set_context(
    struct console *con, const struct page_allocator *allocator, const struct user_program *program
);

void syscall_dispatch(struct syscall_frame *frame);

#endif
